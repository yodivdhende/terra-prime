import { createHmac } from 'node:crypto';
import { deviceRepo } from '$lib/db/device.repo';
import { eventPlayersRepo } from '$lib/db/event_players.repo';
import { getRealtimeBridge, type DeviceLogin, type RealtimeBridge } from '$lib/realtime/registry';
import { isTopicSafeUid } from '$lib/realtime/topics';
import type { Device } from '$lib/types/device';
import type { DeviceCardConfig, EventCards } from '$lib/types/device-card';
import { BadRequest, NotFoundRequest, RequestError } from '$lib/types/errors';
import { readVenueConfig, type VenueConfig } from './venue-config.service';

/**
 * Player cards: the SD card is the player's AguesGuard, and any CYD it is put in becomes theirs.
 *
 * A card's broker password is derived from its UID rather than stored, so asking for the same card
 * twice gives the same card. That is how a broken one is replaced, and it also means the old one
 * keeps working — to cut a lost card off, delete its device and make a new card.
 */
function cardPassword(uid: string, { cardSecret }: VenueConfig): string {
	return createHmac('sha256', cardSecret).update(uid).digest('base64url');
}

function loginFor(device: Device, venue: VenueConfig): DeviceLogin {
	return {
		uid: device.uid,
		password: cardPassword(device.uid, venue),
		roles: device.roles.map(({ role }) => role)
	};
}

function configFor(device: Device, venue: VenueConfig): DeviceCardConfig {
	const { host, httpPort, mqttPort } = venue.server;
	return {
		wifi: venue.wifi,
		// The firmware appends its paths directly, so the trailing slash matters.
		apiUrl: `http://${host}:${httpPort}/api/`,
		domain: host,
		deviceUid: device.uid,
		mqtt: {
			host,
			port: mqttPort,
			username: device.uid,
			password: cardPassword(device.uid, venue)
		}
	};
}

function requireBridge(): RealtimeBridge {
	const bridge = getRealtimeBridge();
	if (bridge === null) {
		throw new RequestError(503, 'realtime bridge is not running in this process');
	}
	return bridge;
}

/** The broker being away is the site's problem to report, not the caller's to fix. */
async function onBroker(work: Promise<void>): Promise<void> {
	try {
		await work;
	} catch (error) {
		throw new RequestError(
			502,
			error instanceof Error ? error.message : 'could not reach the broker'
		);
	}
}

/**
 * Cards for an event's players, or for just `userIds`. Every card returned can already log in: if
 * the broker cannot be reached this fails instead of handing out cards that will not connect.
 */
export async function createEventCards(eventId: number, userIds?: number[]): Promise<EventCards> {
	const venue = await readVenueConfig();
	const bridge = requireBridge();
	const players = (await eventPlayersRepo.getCardHolders(eventId)).filter(
		({ userId }) => userIds == null || userIds.includes(userId)
	);

	const result: EventCards = { cards: [], skipped: [] };
	for (const { userId, playerName, characterVersionId, characterName } of players) {
		if (characterVersionId == null) {
			result.skipped.push({ userId, playerName, reason: 'no character chosen' });
			continue;
		}
		const device = await deviceRepo.ensurePlayerCard({
			playerId: userId,
			playerName,
			characterVersionId
		});
		await onBroker(bridge.ensureDeviceLogin(loginFor(device, venue)));
		result.cards.push({ userId, playerName, characterName, config: configFor(device, venue) });
	}
	return result;
}

/**
 * The card for one registered AguesGuard, whoever it belongs to. Unlike `createEventCards` this
 * does not re-bind anything: the card shows the character the device already points at.
 */
export async function createDeviceCard(deviceId: number): Promise<DeviceCardConfig> {
	const device = await deviceRepo.getWithId(deviceId);
	if (device == null) throw new NotFoundRequest();
	if (device.roles.some(({ role }) => role === 'aguesguard') === false) {
		throw new BadRequest('only an aguesguard has an SD card');
	}
	if (isTopicSafeUid(device.uid) === false) {
		throw new BadRequest('this uid cannot be used on the broker');
	}
	const venue = await readVenueConfig();
	await onBroker(requireBridge().ensureDeviceLogin(loginFor(device, venue)));
	return configFor(device, venue);
}

/** Brings the broker in line with the registry: missing logins added, stray ones removed. */
export async function syncBrokerLogins(): Promise<{ synced: number; skipped: string[] }> {
	const venue = await readVenueConfig();
	const devices = await deviceRepo.getAll();
	// A UID with a wildcard in it cannot be given an ACL, so it is reported rather than attempted.
	const usable = devices.filter(({ uid }) => isTopicSafeUid(uid));
	await onBroker(requireBridge().syncDeviceLogins(usable.map((device) => loginFor(device, venue))));
	return {
		synced: usable.length,
		skipped: devices.filter((device) => usable.includes(device) === false).map(({ uid }) => uid)
	};
}

/**
 * Follows a registry change with the matching login change. The registry is the truth and has
 * already been written, so a failure here is logged and reported as false, not thrown: the sync
 * button on `manage/devices` repairs it.
 */
export async function followDeviceChange(
	before: Device | null,
	after: Device | null
): Promise<boolean> {
	try {
		const bridge = requireBridge();
		if (before != null && before.uid !== after?.uid) await bridge.removeDeviceLogin(before.uid);
		if (after != null) {
			await bridge.ensureDeviceLogin(loginFor(after, await readVenueConfig()));
		}
		return true;
	} catch (error) {
		console.warn(
			`[devices] broker login not updated for ${after?.uid ?? before?.uid}:`,
			error instanceof Error ? error.message : error
		);
		return false;
	}
}
