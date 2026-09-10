<script lang="ts">
	import { ChevronDown } from '@lucide/svelte';

	type Action = { label: string; onclick: () => void; disabled?: boolean };

	let {
		actions,
		label = 'actions',
		disabled = false
	}: { actions: Action[]; label?: string; disabled?: boolean } = $props();

	const id = $props.id();
	let trigger: HTMLButtonElement;
	let menu: HTMLDivElement;
	let open = $state(false);

	/**
	 * A popover is drawn above the page, so a scrolling table cannot clip it — but that also means
	 * it has to be placed by hand, next to its button.
	 */
	function place(event: ToggleEvent) {
		open = event.newState === 'open';
		if (open === false) return;
		const button = trigger.getBoundingClientRect();
		const { offsetWidth: width, offsetHeight: height } = menu;
		const below = button.bottom + 4;
		const fitsBelow = below + height <= window.innerHeight;
		menu.style.top = `${fitsBelow ? below : Math.max(0, button.top - height - 4)}px`;
		menu.style.left = `${Math.max(0, button.right - width)}px`;
	}

	/** It does not follow its button, so it closes when the page moves under it. */
	function close() {
		if (open) menu.hidePopover();
	}

	function run(action: Action) {
		menu.hidePopover();
		action.onclick();
	}
</script>

<svelte:window onscrollcapture={close} onresize={close} />

<button
	bind:this={trigger}
	class="btn trigger"
	type="button"
	popovertarget={id}
	aria-expanded={open}
	{disabled}
>
	{label}
	<ChevronDown size={14} />
</button>
<div bind:this={menu} {id} class="menu" class:placed={open} popover="auto" ontoggle={place}>
	{#each actions as action (action.label)}
		<button class="item" type="button" disabled={action.disabled} onclick={() => run(action)}>
			{action.label}
		</button>
	{/each}
</div>

<style>
	.trigger {
		display: inline-flex;
		align-items: center;
		gap: 6px;
		white-space: nowrap;
	}

	.menu {
		position: fixed;
		inset: auto;
		margin: 0;
		padding: 4px 0;
		min-width: 160px;
		background: var(--color-bg);
		border: 1px solid var(--color-accent);
		border-radius: 4px;
		box-shadow: 0 4px 12px rgba(0, 0, 0, 0.4);
		/* `toggle` fires a moment after it opens; until then it is in the wrong place. */
		visibility: hidden;
	}

	.menu.placed {
		visibility: visible;
	}

	.item {
		display: block;
		width: 100%;
		padding: 8px 12px;
		background: transparent;
		border: none;
		color: var(--color-main);
		font-family: var(--font-mono);
		text-align: left;
		white-space: nowrap;
		cursor: pointer;
	}

	.item:hover:not(:disabled),
	.item:focus-visible {
		color: var(--color-accent);
		background: color-mix(in srgb, var(--color-accent) 10%, transparent);
	}

	.item:disabled {
		opacity: 0.5;
		cursor: not-allowed;
	}
</style>
