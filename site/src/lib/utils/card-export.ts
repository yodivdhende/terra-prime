import type { DeviceCardConfig, PlayerCard } from '$lib/types/device-card';
import type { ZipEntry } from './zip';

/**
 * Laying out player cards in one archive.
 *
 * Several cards get a folder each, and a folder's *contents* go on that player's SD card root. A
 * single card has no folder, so the archive itself unpacks onto the card. Every card is complete:
 * `config.json` plus the whole icon pack.
 */
export function cardEntries(cards: PlayerCard[], icons: ZipEntry[]): ZipEntry[] {
	const folders = cards.length === 1 ? [''] : uniqueFolders(cards);
	return cards.flatMap(({ config }, i) => singleCardEntries(config, icons, folders[i]));
}

/** One card's files. Without a folder the archive unpacks straight onto the card. */
export function singleCardEntries(
	config: DeviceCardConfig,
	icons: ZipEntry[],
	folder = ''
): ZipEntry[] {
	return [
		{
			path: `${folder}config.json`,
			bytes: new TextEncoder().encode(JSON.stringify(config, null, 2))
		},
		...icons.map(({ path, bytes }) => ({ path: folder + path, bytes }))
	];
}

/** Two players can share a name and a character name, so a clash falls back on the user id. */
function uniqueFolders(cards: PlayerCard[]): string[] {
	const names = cards.map(({ playerName, characterName }) =>
		fileSafe(`${playerName} - ${characterName}`)
	);
	const key = (name: string) => name.toLowerCase();
	return names.map((name, i) => {
		const clashes = names.filter((other) => key(other) === key(name)).length > 1;
		return `${clashes ? `${name} ${cards[i].userId}` : name}/`;
	});
}

/** The zip writer only emits ASCII paths, and Windows rejects a trailing dot or space. */
export function fileSafe(name: string): string {
	return name
		.normalize('NFKD')
		.replace(/[^A-Za-z0-9 _-]/g, '')
		.replace(/\s+/g, ' ')
		.trim();
}
