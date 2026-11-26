<script lang="ts">
  import { onMount } from "svelte";
  import * as api from "./lib/api";
  import type { Snapshot, UpdateView } from "./lib/api";
  import { setLanguage, t } from "./lib/i18n";
  import { statusInfo } from "./lib/status";
  import Controls from "./lib/Controls.svelte";
  import Preview from "./lib/Preview.svelte";
  import Settings from "./lib/Settings.svelte";
  import Phones from "./lib/Phones.svelte";
  import Onboarding from "./lib/Onboarding.svelte";
  import UpdateDialog from "./lib/UpdateDialog.svelte";
  import { releasesSince, type Release } from "./lib/releaseNotes";

  let snap = $state<Snapshot | null>(null);
  let screen = $state<"main" | "settings" | "phones" | "wizard">("main");
  let update = $state<UpdateView>({ phase: "idle", version: null, notes: null, progress: null, error: null, portable: false });
  let dialog = $state<{ mode: "update" } | { mode: "whatsNew"; releases: Release[] } | null>(null);

  function apply(s: Snapshot) {
    setLanguage(s.language);
    document.documentElement.classList.toggle("mica", s.mica);
    if (!snap) firstSnapshot(s);
    snap = s;
  }

  function firstSnapshot(s: Snapshot) {
    if (!s.settings.onboardingDone) screen = "wizard";
    const seen = s.settings.lastSeenVersion;
    if (seen === __APP_VERSION__) return;
    // A fresh install has nothing to compare with; an update shows what changed since.
    api.updateSettings({ lastSeenVersion: __APP_VERSION__ });
  }

  function showWhatsNew() {
    if (!snap) return;
    const releases = releasesSince("0.0.0", __APP_VERSION__, snap.language).slice(0, 5);
    dialog = { mode: "whatsNew", releases };
  }

  onMount(() => {
    const unlisten = [api.onState(apply), api.onUpdate((u) => (update = u))];
    api.getState().then(apply);
    api.updateState().then((u) => (update = u));
    return () => {
      for (const u of unlisten) u.then((f) => f());
    };
  });

  // With the camera off the stage repeats what to do next, so the empty space is useful.
  function emptyStage(s: Snapshot) {
    if (s.device?.state === "device" && !s.problem) return { title: t("preview.off"), hint: t("preview.off.hint") };
    const info = statusInfo(s);
    return { title: info.title, hint: info.hint };
  }

  function waitingStage(s: Snapshot) {
    const kind = s.status?.kind;
    if (s.device?.state === "device" && kind !== "error" && kind !== "noPicture" && kind !== "reconnecting") {
      return { title: t("preview.waiting"), hint: "" };
    }
    const info = statusInfo(s);
    return { title: info.title, hint: info.hint };
  }
</script>

{#if snap}
  {#key snap.language}
    {#if screen === "wizard"}
      <Onboarding {snap} ondone={() => (screen = "main")} />
    {:else}
      <main class="layout">
        <header class="ll-brand"><span class="ll-mark">◉</span><div><strong>LensLink</strong><small>by JStudios</small></div><span class="ll-local">{snap.language === "de" ? "LOKAL" : "LOCAL"}</span></header>
        <div class="video">
          <Preview
            cameraOn={snap.cameraOn}
            streaming={snap.cameraOn && snap.status?.kind === "streaming"}
            live={snap.fps > 0 ? t("live.fps", { fps: Math.round(snap.fps) }) : t("live")}
            empty={emptyStage(snap)}
            waiting={waitingStage(snap)} />
          <div class="ll-stats" aria-label="Live diagnostics">
            <div><small>FPS</small><strong>{snap.fps > 0 ? snap.fps.toFixed(1) : "—"}</strong></div>
            <div><small>RX VIDEO</small><strong>{snap.receivedBitrate > 0 ? (snap.receivedBitrate / 1000000).toFixed(1) + " Mb/s" : "—"}</strong></div>
            <div><small>CAPTURE</small><strong>{snap.status?.kind === "streaming" ? snap.status.width + " × " + snap.status.height : "—"}</strong></div>
            <div><small>LINK</small><strong>{snap.device?.state === "device" ? (snap.device.wifi ? "Wi-Fi" : "USB") : "—"}</strong></div>
            <div><small>{snap.language === "de" ? "VERARBEITUNG" : "PROCESSING"}</small><strong>{snap.fps > 0 ? snap.processingMs.toFixed(1) + " ms" : "—"}</strong></div>
            <div title={snap.language === "de" ? "Zusätzliche Ankunftsverzögerung gegenüber dem schnellsten Frame dieser Sitzung; keine End-to-End-Latenz" : "Extra arrival delay relative to the fastest frame in this session; not end-to-end latency"}><small>{snap.language === "de" ? "PUFFERDELTA" : "QUEUE DELTA"}</small><strong>{snap.relativeQueueMs == null ? "—" : snap.relativeQueueMs.toFixed(1) + " ms"}</strong></div>
            <div title={snap.language === "de" ? "Absichtlich beim Wi-Fi-Catch-up übersprungene Frames" : "Frames intentionally skipped by Wi-Fi catch-up"}><small>SKIPPED</small><strong>{snap.status?.kind === "streaming" ? snap.skippedFrames : "—"}</strong></div>
            <div><small>DECODER</small><strong>{snap.hardwareDecode == null ? "—" : (snap.settings.hevc ? "H.265 " : "H.264 ") + (snap.hardwareDecode ? "GPU" : "CPU")}</strong></div>
            <div title={snap.language === "de" ? "Akkutemperatur des Smartphones, nicht SoC- oder Sensorwert" : "Phone battery temperature, not SoC or camera sensor temperature"}><small>{snap.language === "de" ? "AKKU-TEMP." : "BATT. TEMP."}</small><strong>{snap.batteryTempC == null ? "—" : snap.batteryTempC.toFixed(1) + " °C"}</strong></div>
          </div>
          <p class="apps">{t("preview.inApps")}</p>
          <p class="ll-credit">Made with ❤️ by Julian Schmitz from JStudios · Based on Plugcam</p>
        </div>
        <aside>
          {#if screen === "settings"}
            <Settings
              {snap}
              {update}
              onback={() => (screen = "main")}
              onwizard={() => (screen = "wizard")}
              onupdate={() => (dialog = { mode: "update" })}
              onwhatsnew={showWhatsNew} />
          {:else if screen === "phones"}
            <Phones {snap} onback={() => (screen = "main")} />
          {:else}
            <Controls
              {snap}
              {update}
              onsettings={() => (screen = "settings")}
              onphones={() => (screen = "phones")}
              onupdate={() => (dialog = { mode: "update" })} />
          {/if}
        </aside>
      </main>
    {/if}
    {#if dialog}
      <UpdateDialog
        mode={dialog.mode}
        {update}
        releases={dialog.mode === "whatsNew" ? dialog.releases : []}
        language={snap.language}
        onclose={() => (dialog = null)} />
    {/if}
  {/key}
{/if}

<style>
  .layout {
    display: grid;
    grid-template-columns: minmax(0, 1fr) 340px;
    grid-template-rows: auto minmax(0, 1fr);
    height: 100vh;
  }
  .ll-brand { grid-column: 1 / -1; display:flex; align-items:center; gap:12px; padding: 14px 20px 4px; }
  .ll-brand strong { font-size: 21px; display:block; letter-spacing:-.7px; }
  .ll-brand small { font-size:11px; color:var(--text-2); display:block; }
  .ll-mark { width:42px; height:42px; display:grid; place-items:center; font-size:25px; border-radius:15px; background:var(--accent-soft); color:var(--accent-text); }
  .ll-local { margin-left:auto; font-size:10px; letter-spacing:1.6px; color:var(--ok); padding:7px 12px; border-radius:40px; background:var(--ok-soft); }
  .ll-stats { display:grid; grid-template-columns:repeat(4,minmax(0,1fr)); gap:8px; padding:10px; border:1px solid var(--stroke); border-radius:24px; background:var(--card); backdrop-filter:blur(18px); }
  .ll-stats div { text-align:center; min-width:0; }
  .ll-stats small { display:block; font-size:9px; color:var(--text-2); letter-spacing:.8px; }
  .ll-stats strong { font-size:12px; font-variant-numeric:tabular-nums; overflow-wrap:anywhere; }
  .ll-credit { margin:0; text-align:center; font-size:10px; color:var(--text-2); }
  .video {
    display: flex;
    flex-direction: column;
    gap: 8px;
    min-height: 0;
    padding: 12px 0 12px 12px;
  }
  .video > :global(.stage) {
    flex: 1;
  }
  .apps {
    margin: 0;
    font-size: 12px;
    color: var(--text-2);
    text-align: center;
    text-wrap: balance;
  }
  aside {
    overflow-y: auto;
    padding: 16px 16px 16px 20px;
    scrollbar-gutter: stable;
  }
  /* Narrow window: video on top, controls below. */
  @media (max-width: 719px) {
    .layout {
      grid-template-columns: 1fr;
      grid-template-rows:auto;
      height: auto;
    }
    .video {
      padding: 12px 12px 0;
    }
    .video > :global(.stage) {
      flex: none;
      aspect-ratio: 16 / 9;
      height: auto;
    }
    aside {
      overflow: visible;
      padding: 16px 12px;
    }
  }
</style>
