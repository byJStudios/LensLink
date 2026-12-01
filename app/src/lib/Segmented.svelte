<script lang="ts" generics="T extends string | number">
  // A row of mutually exclusive options (radio group).
  let {
    options,
    value,
    label,
    onchange,
  }: {
    options: { value: T; label: string; title?: string; disabled?: boolean }[];
    value: T;
    label: string;
    onchange: (v: T) => void;
  } = $props();
  const enabled=$derived(options.filter(o=>!o.disabled));
  const tabValue=$derived(enabled.some(o=>o.value===value)?value:enabled[0]?.value);
  function key(e:KeyboardEvent,current:T) {
    const index=enabled.findIndex(o=>o.value===current);
    if(!enabled.length||index<0)return;
    const k=e.key;let next=index;
    if(k==="ArrowRight"||k==="ArrowDown")next=(index+1)%enabled.length;
    else if(k==="ArrowLeft"||k==="ArrowUp")next=(index+enabled.length-1)%enabled.length;
    else if(k==="Home")next=0;
    else if(k==="End")next=enabled.length-1;
    else return;
    e.preventDefault();
    const group=(e.currentTarget as HTMLButtonElement).parentElement;
    const buttons=group?.querySelectorAll<HTMLButtonElement>("button:not(:disabled)");
    buttons?.[next]?.focus();
    if(enabled[next].value!==value)onchange(enabled[next].value);
  }
</script>

<div class="seg" role="radiogroup" aria-label={label}>
  {#each options as o (o.value)}
    <button
      type="button"
      role="radio"
      aria-checked={o.value === value}
      tabindex={o.value===tabValue?0:-1}
      onkeydown={(e)=>key(e,o.value)}
      class:on={o.value === value}
      disabled={o.disabled}
      title={o.title}
      onclick={() => o.value !== value && onchange(o.value)}>{o.label}</button>
  {/each}
</div>

<style>
  /* Outer radius 8 = inner 6 + 2 padding. */
  .seg {
    display: flex;
    padding: 2px;
    gap: 2px;
    border-radius: 12px;
    background: var(--control);
    border: 1px solid var(--stroke);
  }
  button {
    flex: 1;
    min-width: 0;
    min-height: 32px;
    padding: 0 6px;
    border: 0;
    border-radius: 9px;
    background: transparent;
    color: var(--text);
    font: inherit;
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
    cursor: pointer;
    transition-property: background-color, box-shadow;
    transition-duration: 150ms;
  }
  button:hover:not(:disabled):not(.on) {
    background: var(--control-hover);
  }
  button.on {
    background: var(--selection);
    color:var(--text);
    font-weight: 600;
  }
  button:disabled {
    color: var(--text-3);
    cursor: default;
  }
  button:focus-visible {
    outline: 2px solid var(--accent);
    outline-offset: -2px;
  }
</style>
