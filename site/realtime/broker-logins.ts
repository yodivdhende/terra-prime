/**
 * Device logins on the broker, managed while it runs.
 *
 * Mosquitto's dynamic-security plugin takes commands on a `$CONTROL` topic and answers on another.
 * The bridge is its administrator, so a card made on the site can connect the moment it is handed
 * out, and a deleted device is cut off just as fast.
 *
 * Each device gets one login and one role of its own, `device:<uid>`, holding exactly what that
 * prop may say and hear. `mqtt/entrypoint.sh` recognises device logins by that role name.
 *
 * Changing a login makes the plugin drop that client's connection, so a fingerprint of what was
 * last written is kept in the login's description and an unchanged one is left alone. Without it,
 * downloading a spare card or pressing "sync" would knock props offline mid-game.
 *
 * Runs under type stripping, like everything in this folder — see `./index.ts`.
 */

import { createHash, randomUUID } from 'node:crypto';
import type { MqttClient } from 'mqtt';
import type { DeviceLogin } from '../src/lib/realtime/registry.ts';
import {
	BROADCAST_NOTIFY_TOPIC,
	EVENT_TOPICS,
	LIGHT_CUE_TOPIC,
	deviceCommandTopic,
	deviceStatusTopic,
	isTopicSafeUid
} from '../src/lib/realtime/topics.ts';

const CONTROL_TOPIC = '$CONTROL/dynamic-security/v1';
const RESPONSE_TOPIC = `${CONTROL_TOPIC}/response`;
const RESPONSE_TIMEOUT_MS = 5000;
const DEVICE_ROLE_PREFIX = 'device:';

type Acl = { acltype: string; topic: string; allow: boolean };
type ControlResponse = { error?: string; data?: Record<string, unknown> };
type Pending = {
	resolve: (response: ControlResponse) => void;
	reject: (error: Error) => void;
	timer: NodeJS.Timeout;
};

const send = (topic: string): Acl => ({ acltype: 'publishClientSend', topic, allow: true });
const hear = (topic: string): Acl => ({ acltype: 'subscribeLiteral', topic, allow: true });

/**
 * What a device may do. Never publishing a command, its own included: a prop that walks out of the
 * room in someone's pocket must not be able to drive the screens still in it.
 *
 * Event topics follow the role, because that is what the hardware can actually witness. `port/*`
 * belongs to the AguesGuard: it reads the Port's UID over UART and reports the pairing. Ports and
 * printers have no network of their own, so they get nothing.
 */
function aclsFor({ uid, roles }: DeviceLogin): Acl[] {
	const acls = [
		send(deviceStatusTopic(uid)),
		hear(deviceCommandTopic(uid)),
		hear(BROADCAST_NOTIFY_TOPIC)
	];
	if (roles.includes('aguesguard')) {
		acls.push(
			send(EVENT_TOPICS.portConnected),
			send(EVENT_TOPICS.portDisconnected),
			send(EVENT_TOPICS.printerConnected),
			send(EVENT_TOPICS.printTaken)
		);
	}
	if (roles.includes('game')) acls.push(send(EVENT_TOPICS.gameWon));
	if (roles.includes('light')) acls.push(hear(LIGHT_CUE_TOPIC));
	return acls;
}

export class BrokerLogins {
	private readonly pending = new Map<string, Pending>();
	private readonly client: MqttClient;

	constructor(client: MqttClient) {
		this.client = client;
	}

	/** Resubscribed on every connect: the bridge's sessions are clean. */
	public async start(): Promise<void> {
		await this.client.subscribeAsync(RESPONSE_TOPIC, { qos: 1 });
	}

	/** The broker went away, so nothing in flight will be answered. */
	public abort(): void {
		for (const id of [...this.pending.keys()]) {
			this.settle(id)?.reject(new Error('the broker connection closed'));
		}
	}

	/** True when the message was an answer to one of our commands. */
	public handleMessage(topic: string, raw: string): boolean {
		if (topic !== RESPONSE_TOPIC) return false;
		try {
			const { responses } = JSON.parse(raw) as {
				responses?: (ControlResponse & { correlationData?: string })[];
			};
			for (const response of responses ?? []) {
				if (response.correlationData != null) {
					this.settle(response.correlationData)?.resolve(response);
				}
			}
		} catch {
			console.warn('[realtime] unreadable dynamic-security response');
		}
		return true;
	}

	public async ensure(login: DeviceLogin): Promise<void> {
		const { uid, password } = login;
		if (isTopicSafeUid(uid) === false) throw new Error(`unusable device uid: ${uid}`);

		const rolename = DEVICE_ROLE_PREFIX + uid;
		const acls = aclsFor(login);
		const fingerprint = createHash('sha256')
			.update(JSON.stringify([password, acls]))
			.digest('hex');

		const current = await this.send('getClient', { username: uid });
		const client = current.data?.client as
			| { textdescription?: string; roles?: { rolename: string }[] }
			| undefined;
		if (client != null) {
			// The bridge and the light rig are clients too. A device registered under one of their
			// names must not be able to overwrite them.
			if (client.roles?.some((role) => role.rolename === rolename) !== true) {
				throw new Error(`"${uid}" is already a broker login that is not a device`);
			}
			if (client.textdescription === fingerprint) return;
		}

		// Written last, so an attempt that dies halfway does not look finished to the next one.
		const role = { rolename, acls };
		if ((await this.send('createRole', role)).error != null) {
			await this.demand('modifyRole', role);
		}
		await this.demand(client == null ? 'createClient' : 'modifyClient', {
			username: uid,
			password,
			textname: 'device',
			textdescription: fingerprint,
			roles: [{ rolename }]
		});
	}

	/** Removing a login that is not there is fine; the point is that it is gone. */
	public async remove(uid: string): Promise<void> {
		const rolename = DEVICE_ROLE_PREFIX + uid;
		const { data } = await this.send('getClient', { username: uid });
		const client = data?.client as { roles?: { rolename: string }[] } | undefined;
		if (client?.roles?.some((role) => role.rolename === rolename) === true) {
			await this.demand('deleteClient', { username: uid });
		}
		await this.send('deleteRole', { rolename });
	}

	/** Makes the broker's device logins exactly this list. */
	public async sync(logins: DeviceLogin[]): Promise<void> {
		for (const login of logins) await this.ensure(login);

		const wanted = new Set(logins.map(({ uid }) => uid));
		const { data } = await this.demand('listRoles', {});
		for (const rolename of (data?.roles as string[] | undefined) ?? []) {
			if (rolename.startsWith(DEVICE_ROLE_PREFIX) === false) continue;
			const uid = rolename.slice(DEVICE_ROLE_PREFIX.length);
			if (wanted.has(uid) === false) await this.remove(uid);
		}
	}

	private async demand(command: string, body: object): Promise<ControlResponse> {
		const response = await this.send(command, body);
		if (response.error != null) throw new Error(`broker refused ${command}: ${response.error}`);
		return response;
	}

	private send(command: string, body: object): Promise<ControlResponse> {
		const correlationData = randomUUID();
		return new Promise((resolve, reject) => {
			const timer = setTimeout(() => {
				this.settle(correlationData)?.reject(
					new Error('the broker did not answer - is the dynamic-security plugin loaded?')
				);
			}, RESPONSE_TIMEOUT_MS);
			this.pending.set(correlationData, { resolve, reject, timer });
			this.client
				.publishAsync(
					CONTROL_TOPIC,
					JSON.stringify({ commands: [{ command, ...body, correlationData }] }),
					{ qos: 1 }
				)
				.catch((error: Error) => this.settle(correlationData)?.reject(error));
		});
	}

	private settle(correlationData: string): Pending | undefined {
		const entry = this.pending.get(correlationData);
		if (entry == null) return undefined;
		clearTimeout(entry.timer);
		this.pending.delete(correlationData);
		return entry;
	}
}
