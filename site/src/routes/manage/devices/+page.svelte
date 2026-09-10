<script lang="ts">
	import { onMount } from 'svelte';
	import { resolve } from '$app/paths';
	import { CirclePlus, Wifi, WifiOff } from '@lucide/svelte';
	import ActionMenu from '$lib/components/action-menu.svelte';
	import DataTable from '$lib/components/data-table.svelte';
	import type { Device } from '$lib/types/device';
	import type { DeviceCardConfig } from '$lib/types/device-card';
	import { TOAST_MANAGER } from '$lib/managers/toast-manager.svelte';
	import { REALTIME_MANAGER } from '$lib/managers/realtime-manager.svelte';
	import { fileSafe, singleCardEntries } from '$lib/utils/card-export';
	import { loadCardIcons } from '$lib/utils/card-icons';
	import { downloadFile } from '$lib/utils/download';
	import { createZip } from '$lib/utils/zip';
	import { isWebSerialSupported, programUid } from '$lib/utils/web-serial';
	import type { PageProps } from './$types';

	let { data }: PageProps = $props();

	/**
	 * `roles` is flattened to a string so the table's per-column filter can search it — a device's
	 * roles are now the only thing that says what the device is. `liveLabel` is there for the same
	 * reason: the table filters on `String(item[key])`, so the column it filters has to be text.
	 *
	 * `live` comes from the realtime feed rather than the registry: whether a prop is answering is
	 * not something the database knows, and the retained status topic is the authority on it.
	 */
	let devices = $derived(
		data.devices.map((device: Device) => {
			const live = REALTIME_MANAGER.device(device.uid);
			return {
				...device,
				roleNames: device.roles.map(({ role }) => role).join(', '),
				live,
				liveLabel: live == null ? 'never seen' : live.online ? 'online' : 'offline'
			};
		})
	);

	/** The row that is working, and what it is doing. */
	let busy: { deviceId: number; label: string } | null = $state(null);
	const webSerial = isWebSerialSupported();

	onMount(() => REALTIME_MANAGER.connect());

	const columns = [
		{ label: 'Id', key: 'id' },
		{ label: 'Name', key: 'name' },
		{ label: 'Uid', key: 'uid' },
		{ label: 'Roles', key: 'roleNames' },
		{ label: 'Live', key: 'liveLabel' },
		{ label: '', key: 'actions' }
	];

	async function program(device: { id: number; uid: string }) {
		busy = { deviceId: device.id, label: 'programming…' };
		try {
			const result = await programUid(device.uid);
			if (result.ok) TOAST_MANAGER.success('Uid written to the board');
			else TOAST_MANAGER.error(result.error);
		} finally {
			busy = null;
		}
	}

	/** The zip unpacks onto the card root. It is built here because the icons need a canvas. */
	async function downloadCard(device: { id: number; name: string }) {
		busy = { deviceId: device.id, label: 'building…' };
		try {
			const response = await fetch(`/api/devices/${device.id}/card`, { method: 'post' });
			if (response.ok === false) {
				const body = await response.json().catch(() => null);
				throw new Error(body?.message ?? 'could not create the card');
			}
			const config: DeviceCardConfig = await response.json();
			downloadFile(
				createZip(singleCardEntries(config, await loadCardIcons())),
				`${fileSafe(`sd card ${device.name}`)}.zip`,
				'application/zip'
			);
		} catch (err) {
			TOAST_MANAGER.error(err instanceof Error ? err.message : 'Something went wrong');
		} finally {
			busy = null;
		}
	}

	function actionsFor(device: Device) {
		const working = busy !== null;
		return [
			...(webSerial
				? [{ label: 'program via USB', disabled: working, onclick: () => program(device) }]
				: []),
			{
				label: 'send virus',
				disabled: REALTIME_MANAGER.brokerConnected === false,
				onclick: () => showScreen(device.uid, 'virus')
			},
			...(device.roles.some(({ role }) => role === 'aguesguard')
				? [{ label: 'download SD card', disabled: working, onclick: () => downloadCard(device) }]
				: [])
		];
	}

	let syncing = $state(false);

	/** Puts the broker's logins back in line with this list, after a broker reset for instance. */
	async function syncLogins() {
		syncing = true;
		try {
			const response = await fetch('/api/devices/sync-logins', { method: 'post' });
			const body = await response.json().catch(() => null);
			if (response.ok === false) {
				TOAST_MANAGER.error(body?.message ?? 'could not sync the broker logins');
				return;
			}
			TOAST_MANAGER.success(`${body.synced} broker logins in sync`);
			if (body.skipped.length > 0) {
				TOAST_MANAGER.error(`unusable uid: ${body.skipped.join(', ')}`);
			}
		} catch (err) {
			TOAST_MANAGER.error(err instanceof Error ? err.message : 'Something went wrong');
		} finally {
			syncing = false;
		}
	}

	async function showScreen(uid: string, screen: string) {
		const result = await REALTIME_MANAGER.sendDeviceCommand(uid, { kind: 'cyd.show', screen });
		if (result.ok) TOAST_MANAGER.success(`sent ${screen}`);
		else TOAST_MANAGER.error(result.error);
	}
</script>

<main>
	<div class="actions">
		<span class="broker" class:online={REALTIME_MANAGER.brokerConnected}>
			{#if REALTIME_MANAGER.brokerConnected}
				<Wifi size="16" /> broker connected
			{:else}
				<WifiOff size="16" /> broker unreachable
			{/if}
		</span>
		<button
			class="btn"
			type="button"
			disabled={syncing || REALTIME_MANAGER.brokerConnected === false}
			onclick={syncLogins}
		>
			{syncing ? 'syncing…' : 'sync broker logins'}
		</button>
		<a href={resolve('/manage/devices/new')} aria-label="new device"><CirclePlus /></a>
	</div>
	<DataTable items={devices} {columns}>
		{#snippet row(item)}
			{@const device = item as (typeof devices)[0]}
			<tr>
				<td><a href={resolve('/manage/devices/[id]', { id: String(device.id) })}>{device.id}</a></td
				>
				<td>{device.name}</td>
				<td>{device.uid}</td>
				<td>{device.roleNames === '' ? 'unclassified' : device.roleNames}</td>
				<td>
					{#if device.live == null}
						<span class="unseen">never seen</span>
					{:else if device.live.online}
						online{device.live.battery == null ? '' : ` · ${device.live.battery}%`}{device.live
							.wifiStrength == null
							? ''
							: ` · ${device.live.wifiStrength}/4`}
					{:else}
						offline
					{/if}
				</td>
				<td>
					<ActionMenu
						label={busy?.deviceId === device.id ? busy.label : 'actions'}
						disabled={busy?.deviceId === device.id}
						actions={actionsFor(device)}
					/>
				</td>
			</tr>
		{/snippet}
	</DataTable>
</main>

<style>
	main {
		display: flex;
		flex-direction: column;
		justify-content: end;
		align-items: end;
		gap: 8px;
		padding: 16px;
	}

	.actions {
		display: flex;
		align-items: center;
		gap: 12px;
	}

	.broker {
		display: inline-flex;
		align-items: center;
		gap: 6px;
		font-size: 0.85em;
		opacity: 0.7;
	}

	.broker.online {
		opacity: 1;
		color: var(--color-accent);
	}

	.unseen {
		opacity: 0.5;
	}
</style>
