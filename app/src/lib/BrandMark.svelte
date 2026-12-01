<script lang="ts">
  import { onMount } from "svelte";
  let stage = $state(0);
  let blink = $state(true);
  onMount(() => {
    const motion=matchMedia("(prefers-reduced-motion: reduce)");
    const contrast=matchMedia("(forced-colors: active)");
    let timer: ReturnType<typeof setTimeout> | undefined;
    function reset() {
      clearTimeout(timer);
      stage=motion.matches||contrast.matches?2:0; blink=true;
      if(!motion.matches&&!contrast.matches) timer=setTimeout(tick,400);
    }
    function tick() {
      if(motion.matches||contrast.matches){stage=2;blink=true;return;}
      if(stage<2){stage++;blink=true;}else blink=!blink;
      timer=setTimeout(tick,stage<2?400:550);
    }
    motion.addEventListener("change",reset);contrast.addEventListener("change",reset);
    reset();
    return ()=>{clearTimeout(timer);motion.removeEventListener("change",reset);contrast.removeEventListener("change",reset);};
  });
</script>
<svg class="monogram" viewBox="0 0 276.23 102" aria-hidden="true" fill="currentColor">
  <path d="M29 14 L10 14 L37 49 L0 85 L20 85 L60 49 Z" transform="translate(8 8)"/>
  <path d="M27.52 0 L45.52 0 L23.44 69 L64.44 69 L59 86 L0 86 Z" transform="translate(62.16 8)" opacity={stage>=1?1:0}/>
  <path d="M27.52 0 L45.52 0 L23.44 69 L64.44 69 L59 86 L0 86 Z" transform="translate(127.16 8)" opacity={stage>=2?1:0}/>
  <path d="M0 86 L66 86 L71 70 L5 70 Z" transform={"translate("+[45.67,132.23,197.23][stage]+" 8)"} opacity={blink?1:0}/>
</svg>
<style>
  .monogram { width:78px;height:28px;display:block;flex:none;pointer-events:none; }
</style>
