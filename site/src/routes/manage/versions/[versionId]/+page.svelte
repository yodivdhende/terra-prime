<script lang="ts">
	import CharacterVersionShop from '$lib/components/character-version-shop.svelte';
	import { invalidateAll } from '$app/navigation';
	import { resolve } from '$app/paths';
	import { createCharacterManager } from '$lib/managers/character-manager.svelte';
	import { type PageProps } from './$types';
	import { TOAST_MANAGER } from '$lib/managers/toast-manager.svelte';

	let { data }: PageProps = $props();

	const manager = createCharacterManager();

	$effect(() => {
		if (data.character) manager.character = data.character;
		if (data.version) manager.version = data.version;
		manager.setCatalog(data.expertise ?? []);
	});

	const expertise = $derived(data.expertise);
	const items = $derived(data.items);
	const implants = $derived(data.implants);

	let saving = $state(false);
	let saveError = $state<string | null>(null);
	let saved = $state(false);
	let refreshing = $state(false);

	/**
	 * Put this character's implants back to full. Recharging is an admin action — the player's
	 * handheld only ever spends charges — so this is the control room's counterpart to the
	 * activation button on the prop.
	 */
	async function refreshCharges() {
		const versionId = manager.version.id;
		if (versionId == null) return;
		refreshing = true;
		try {
			const result = await fetch(`/api/characters/versions/${versionId}/implants/refresh`, {
				method: 'post'
			});
			if (result.ok) {
				const { refreshed }: { refreshed: number } = await result.json();
				TOAST_MANAGER.success(
					refreshed === 0 ? 'No implants to recharge' : `Recharged ${refreshed} implants`
				);
				await invalidateAll();
			} else {
				TOAST_MANAGER.error(`Recharge failed (${result.status})`);
			}
		} catch (err) {
			TOAST_MANAGER.error(err instanceof Error ? err.message : 'Something went wrong');
		} finally {
			refreshing = false;
		}
	}

	async function save() {
		if (manager.character.id == null || manager.version.id == null) return;
		saving = true;
		saveError = null;
		saved = false;
		try {
			const result = await fetch(
				`/api/characters/${manager.character.id}/versions/${manager.version.id}`,
				{
					method: 'post',
					body: JSON.stringify($state.snapshot(manager.version)),
					headers: { 'content-type': 'application/json' }
				}
			);
			if (result.ok) {
				saved = true;
				TOAST_MANAGER.success('Version saved');
			} else {
				saveError = `save failed (${result.status})`;
				TOAST_MANAGER.error(`Save failed (${result.status})`);
			}
		} catch (err) {
			saveError = `${err}`;
			TOAST_MANAGER.error(err instanceof Error ? err.message : 'Something went wrong');
		} finally {
			saving = false;
		}
	}
</script>

<main>
	{#if manager.character.id == null || manager.version.id == null}
		<a href={resolve('/manage/characters')}>back</a>
		<p class="status">not found</p>
	{:else}
		<a href={resolve('/manage/characters/[id]', { id: String(manager.character.id) })}>back</a>

		<div class="shop-wrapper">
			<CharacterVersionShop
				bind:character={manager.character}
				bind:version={manager.version}
				{expertise}
				{items}
				{implants}
				expertiseManager={manager.expertiseManager}
			/>
		</div>

		<div class="actions">
			{#if saveError}
				<span class="error">{saveError}</span>
			{:else if saved}
				<span class="success">saved</span>
			{/if}
			<button class="btn" onclick={refreshCharges} disabled={refreshing}>
				{refreshing ? 'recharging…' : 'recharge implants'}
			</button>
			<button class="btn" onclick={save} disabled={saving}>
				{saving ? 'saving…' : 'save'}
			</button>
		</div>
	{/if}
</main>

<style>
	main {
		display: flex;
		flex-direction: column;
		padding: 8px;
		min-width: 60vw;
		height: 90vh;
		box-sizing: border-box;
	}

	.shop-wrapper {
		flex: 1;
		min-height: 0;
		overflow: hidden;
		margin-top: 8px;
	}

	:global(.overview) {
		margin-top: 8px;
		flex-shrink: 0;
	}

	.actions {
		display: flex;
		align-items: center;
		gap: 12px;
		padding: 8px 0;
		margin-top: 8px;
		border-top: 1px solid silver;
	}

	button {
		padding: 6px 16px;
		cursor: pointer;
	}

	button:disabled {
		opacity: 0.5;
		cursor: not-allowed;
	}

	.error {
		font-size: 0.8rem;
		color: #d95c5c;
	}

	.success {
		font-size: 0.8rem;
		color: #4caf82;
	}

	.status {
		font-size: 0.8rem;
		opacity: 0.5;
	}
</style>
