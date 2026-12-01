<script lang="ts">
  // Native select dressed as a Windows combo box, with an optional leading icon.
  import type { Snippet } from "svelte";
  import { ChevronDown } from "@lucide/svelte";

  let {
    value,
    options,
    label,
    icon,
    onchange,
  }: {
    value: string;
    options: { value: string; label: string }[];
    label: string;
    icon?: Snippet;
    onchange: (v: string) => void;
  } = $props();
</script>

<label class="select" title={label}>
  {#if icon}<span class="lead">{@render icon()}</span>{/if}
  <select aria-label={label} {value} onchange={(e) => onchange(e.currentTarget.value)}>
    {#each options as o (o.value)}<option value={o.value}>{o.label}</option>{/each}
  </select>
  <ChevronDown size={16} class="chevron" aria-hidden="true" />
</label>

<style>
  .select {
    position: relative;
    display: flex;
    align-items: center;
    min-width: 0;
    min-height: 38px;
    box-sizing: border-box;
    border-radius: 10px;
    border: 1px solid var(--stroke);
    background: var(--control);
    color: var(--text-2);
    transition-property: background-color;
    transition-duration: 150ms;
  }
  .select:hover {
    background: var(--control);
    border-color:var(--text-2);
  }
  .select:focus-within {
    outline: 2px solid var(--accent);
    outline-offset: 1px;
  }
  .lead {
    position: absolute;
    inset-inline-start: 10px;
    display: grid;
    pointer-events: none;
  }
  select {
    appearance: none;
    flex: 1;
    min-width: 0;
    box-sizing: border-box;
    min-height: 36px;
    align-self: stretch;
    padding: 6px 32px 6px 12px;
    line-height: 1.4;
    border: 0;
    background: transparent;
    color: var(--text);
    font: inherit;
    text-overflow: ellipsis;
    cursor: pointer;
    outline: none;
    border-radius: 9px;
  }
  .lead + select {
    padding-inline-start: 36px;
  }
  option {
    background: var(--card-solid);
    color: var(--text);
  }
  .select :global(.chevron) {
    position: absolute;
    inset-inline-end: 10px;
    pointer-events: none;
  }
  @supports (appearance:base-select) {
    select {appearance:base-select;display:flex;align-items:center;justify-content:flex-start;}
    select::picker-icon {display:none;}
  }
  .select:has(select:disabled){background:var(--panel);color:var(--text-3);}
  select:disabled{cursor:default;color:var(--text-3);}

</style>
