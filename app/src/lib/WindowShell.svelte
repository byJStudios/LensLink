<script lang="ts">
  import { onMount } from "svelte";
  import { getCurrentWindow } from "@tauri-apps/api/window";
  import { invoke } from "@tauri-apps/api/core";
  import type { Snippet } from "svelte";
  import type { Theme } from "./api";
  import BrandMark from "./BrandMark.svelte";
  import { Palette } from "@lucide/svelte";
  let { theme, german, ready, ontheme, children }: {
    theme:Theme;german:boolean;ready:boolean;ontheme:(theme:Theme)=>void;children:Snippet;
  }=$props();
  let maximized=$state(false);
  let contrast=$state(false);
  let mounted=$state(false);
  const win=getCurrentWindow();
  const next=()=>theme==="oled"?"dark":theme==="dark"?"light":"oled";
  const label=$derived(theme==="oled"?"OLED":theme==="dark"?(german?"Dunkel":"Dark"):(german?"Hell":"Light"));
  async function refresh(){try{maximized=await win.isMaximized();}catch(e){console.warn("Window state",e);}}
  function action(p:Promise<unknown>){p.catch(e=>console.warn("Window action",e));}
  function menu(e:MouseEvent){e.preventDefault();action(invoke("window_system_menu"));}
  onMount(()=>{
    const forced=matchMedia("(forced-colors: active)");
    const onContrast=()=>{contrast=forced.matches;};
    onContrast();forced.addEventListener("change",onContrast);
    let timer:ReturnType<typeof setTimeout>;
    const unlisten=win.onResized(()=>{clearTimeout(timer);timer=setTimeout(refresh,60);});
    refresh();mounted=true;
    return()=>{clearTimeout(timer);forced.removeEventListener("change",onContrast);unlisten.then(f=>f()).catch(()=>{});};
  });
  $effect(()=>{
    const root=document.documentElement;
    if(root.dataset.theme!==theme){
      root.classList.add("theme-changing");root.dataset.theme=theme;
      requestAnimationFrame(()=>requestAnimationFrame(()=>root.classList.remove("theme-changing")));
    }
    document.documentElement.dataset.maximized=String(maximized);
    if(mounted) action(invoke("apply_window_theme",{theme,highContrast:contrast}));
  });
</script>
<div class="window-frame" class:maximized>
  <!-- svelte-ignore a11y_no_static_element_interactions (native titlebar system menu) -->
  <header class="titlebar" data-tauri-drag-region oncontextmenu={menu}>
    <div class="brand" data-tauri-drag-region>
      <BrandMark/>
      <div class="brand-label"><strong>LensLink</strong><small>by JStudios</small></div>
    </div>
    <div class="drag-space" data-tauri-drag-region></div>
    <span class="local-chip" data-tauri-drag-region><i></i>{german?"Lokal":"Local"}</span>
    <button class="btn theme-button" disabled={!ready} onclick={()=>ontheme(next())} title={german?"Farbschema wechseln":"Change theme"} aria-label={(german?"Farbschema wechseln: ":"Change theme: ")+label}><Palette size={15}/><span>{label}</span></button>
    <div class="caption-buttons">
      <button class="caption" title={german?"Minimieren":"Minimize"} aria-label={german?"Minimieren":"Minimize"} onclick={()=>action(win.minimize())}><span class="caption-glyph" aria-hidden="true">&#xE921;</span></button>
      <button class="caption" title={maximized?(german?"Wiederherstellen":"Restore"):(german?"Maximieren":"Maximize")} aria-label={maximized?(german?"Wiederherstellen":"Restore"):(german?"Maximieren":"Maximize")} onclick={()=>action(win.toggleMaximize().then(refresh))}><span class="caption-glyph" aria-hidden="true">{maximized?"\uE923":"\uE922"}</span></button>
      <button class="caption close" title={german?"Schließen":"Close"} aria-label={german?"Schließen":"Close"} onclick={()=>action(win.close())}><span class="caption-glyph" aria-hidden="true">&#xE8BB;</span></button>
    </div>
  </header>
  <div class="window-content">{@render children()}</div>
</div>
<style>
  .window-frame{box-sizing:border-box;display:flex;flex-direction:column;gap:16px;height:100dvh;width:100%;min-width:0;background:var(--bg);border:1px solid var(--stroke);border-radius:12px;overflow:hidden;padding:12px 24px 18px;}
  .window-frame.maximized{border:0;border-radius:0;padding:18px 32px 24px;}
  .titlebar{display:flex;align-items:center;gap:9px;min-height:44px;flex:none;user-select:none;}
  .brand{display:flex;align-items:center;gap:12px;min-width:0;white-space:nowrap;}
  .brand-label{pointer-events:none;display:flex;flex-direction:column;line-height:1.15;}
  .brand-label strong{font-size:20px;font-weight:600;letter-spacing:-.3px;}
  .brand-label small{font-size:11px;color:var(--text-2);}
  .drag-space{min-width:8px;align-self:stretch;flex:1;}
  .local-chip{display:flex;align-items:center;gap:7px;background:var(--accent-soft);color:var(--accent-text);border-radius:8px;padding:7px 12px;font-size:12px;white-space:nowrap;}
  .local-chip i{width:6px;height:6px;border-radius:50%;background:var(--ok);pointer-events:none;}
  .theme-button{min-height:32px;padding:0 10px;gap:7px;border-radius:10px;font-size:12px;}
  .caption-buttons{display:flex;gap:2px;align-items:center;}
  .caption{width:42px;height:36px;border:0;border-radius:9px;padding:0;background:transparent;color:var(--text);display:grid;place-items:center;cursor:pointer;flex:none;}
  .caption:hover{background:var(--control);}
  .caption.close:hover{background:#c42b1c;color:white;}
  .caption:active{opacity:.7;}
  .window-content{min-width:0;min-height:0;flex:1;overflow:hidden;}
  @media(max-width:800px){.brand-label strong{font-size:18px;}.caption{width:36px;}.titlebar{gap:6px;}}
  .caption-glyph{font-family:"Segoe MDL2 Assets","Segoe Fluent Icons";font-size:12px;line-height:1;}
</style>
