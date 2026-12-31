import { readFile } from 'node:fs/promises';
import { RequestError } from '$lib/types/errors';

/**
 * The venue file: which WiFi the props join and where this server is on that network.
 *
 * A local file on the server, `config/venue.json`, and deliberately not something the site can
 * edit. It is read on every use, so changing it needs no restart.
 */
export type VenueConfig = {
	wifi: { ssid: string; password: string };
	/** The server's fixed address on the venue network. It ends up on every card. */
	server: { host: string; httpPort: number; mqttPort: number };
	/** Every card's broker password is derived from this. Changing it invalidates all of them. */
	cardSecret: string;
};

const EXAMPLE_SECRET_PREFIX = 'replace-with';
const MIN_SECRET_LENGTH = 16;

function venueConfigPath(): string {
	return process.env.VENUE_CONFIG || '../config/venue.json';
}

export async function readVenueConfig(): Promise<VenueConfig> {
	const path = venueConfigPath();
	let parsed: unknown;
	try {
		parsed = JSON.parse(await readFile(path, 'utf8'));
	} catch (error) {
		if (error instanceof SyntaxError) throw unusable(`${path} is not valid JSON`);
		throw unusable(`cannot read ${path} - copy config/venue.example.json to config/venue.json`);
	}

	const text = (key: string, { allowEmpty = false } = {}): string => {
		const value = lookup(parsed, key);
		if (typeof value !== 'string' || (allowEmpty === false && value.trim() === '')) {
			throw unusable(`"${key}" is missing from ${path}`);
		}
		return value;
	};
	const port = (key: string): number => {
		const value = lookup(parsed, key);
		if (Number.isInteger(value) === false || Number(value) < 1 || Number(value) > 65535) {
			throw unusable(`"${key}" in ${path} is not a port number`);
		}
		return Number(value);
	};

	const host = text('server.host').trim();
	if (/^[A-Za-z0-9.-]+$/.test(host) === false) {
		throw unusable(`"server.host" in ${path} must be a bare address, like 192.168.1.10`);
	}
	if (host === 'localhost' || host.startsWith('127.')) {
		throw unusable(`"server.host" in ${path} must be the server's address on the venue network`);
	}
	const cardSecret = text('cardSecret');
	if (cardSecret.length < MIN_SECRET_LENGTH || cardSecret.startsWith(EXAMPLE_SECRET_PREFIX)) {
		throw unusable(`"cardSecret" in ${path} must be a random string - try openssl rand -hex 32`);
	}

	return {
		// An open network has no password, but it has to say so.
		wifi: { ssid: text('wifi.ssid'), password: text('wifi.password', { allowEmpty: true }) },
		server: { host, httpPort: port('server.httpPort'), mqttPort: port('server.mqttPort') },
		cardSecret
	};
}

function lookup(source: unknown, key: string): unknown {
	return key
		.split('.')
		.reduce<unknown>(
			(value, part) =>
				typeof value === 'object' && value !== null
					? (value as Record<string, unknown>)[part]
					: undefined,
			source
		);
}

function unusable(message: string): RequestError {
	return new RequestError(500, message);
}
