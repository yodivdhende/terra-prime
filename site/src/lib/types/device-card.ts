/** `/config.json` on a player's SD card, exactly as `cyd/src/sd-reader.cpp` reads it. */
export type DeviceCardConfig = {
	wifi: { ssid: string; password: string };
	apiUrl: string;
	domain: string;
	deviceUid: string;
	mqtt: { host: string; port: number; username: string; password: string };
};

export type PlayerCard = {
	userId: number;
	playerName: string;
	characterName: string;
	config: DeviceCardConfig;
};

export type SkippedCard = { userId: number; playerName: string; reason: string };

export type EventCards = { cards: PlayerCard[]; skipped: SkippedCard[] };
