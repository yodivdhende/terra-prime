import type { Expertise, ExpertiseGroup } from '$lib/db/expertise.repo';
import { buildIconEntries } from './icon-export';
import { rasterizeSvgAlpha } from './rasterize-svg';
import type { ZipEntry } from './zip';

/** The icon pack every card carries. Browser only: rasterizing the SVGs needs a canvas. */
export async function loadCardIcons(): Promise<ZipEntry[]> {
	const [expertise, groups] = await Promise.all([
		getJson<Expertise[]>('/api/expertise'),
		getJson<ExpertiseGroup[]>('/api/expertise/groups')
	]);
	const withIds = (items: (Expertise | ExpertiseGroup)[]) =>
		items.flatMap((item) => (item.id == null ? [] : [{ id: item.id, icon: item.icon }]));
	const { entries } = await buildIconEntries(
		{ expertise: withIds(expertise), groups: withIds(groups) },
		rasterizeSvgAlpha
	);
	return entries;
}

async function getJson<T>(path: string): Promise<T> {
	const response = await fetch(path);
	if (response.ok === false) throw new Error(`could not load ${path}`);
	return response.json();
}
