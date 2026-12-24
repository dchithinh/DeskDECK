import { Fragment, useEffect, useRef, useState } from "react";
import { flushSync } from "react-dom";

type IconName =
  | "arrow"
  | "back"
  | "bulb"
  | "camera"
  | "check"
  | "chevron"
  | "cloud"
  | "close"
  | "clock"
  | "droplet"
  | "fan"
  | "focus"
  | "home"
  | "info"
  | "chip"
  | "globe"
  | "hourglass"
  | "lantern"
  | "scroll"
  | "wrench"
  | "lock"
  | "minus"
  | "moon"
  | "music"
  | "pause"
  | "play"
  | "plus"
  | "rain"
  | "settings"
  | "snow"
  | "spark"
  | "storm"
  | "sun"
  | "thermometer"
  | "wifi"
  | "wind";

/* Where a right swipe goes back to; the screen is drawn under the one being swiped away. */
const BACK_TO: Record<string, string> = {
  "crew": "home",
  "weather-settings": "weather",
  "focus-settings": "focus",
  "wifi-settings": "settings",
  "sleep-settings": "settings",
  "panel-info": "settings",
  "sleep-timeout": "sleep-settings",
  "idle-timeout": "sleep-settings",
};

/* Small ship's helm drawn inside a title ribbon: the hint that the ribbon opens settings. */
function Helm() {
  const spokes = Array.from({ length: 8 }, (_, i) => {
    const a = (i * Math.PI) / 4;
    return [Math.cos(a) * 8.6, Math.sin(a) * 8.6];
  });
  return (
    <svg className="ribbon-helm" viewBox="-12 -12 24 24" aria-hidden="true">
      {(["#142536", "#c98b4e"] as const).map((c, layer) => (
        <g key={c}>
          <circle r="5.4" fill="none" stroke={c} strokeWidth={layer ? 1.6 : 3.4} />
          {spokes.map(([x, y], i) => (
            <g key={i}>
              <line x2={x} y2={y} stroke={c} strokeWidth={layer ? 1.4 : 3.2} strokeLinecap="round" />
              <circle cx={x} cy={y} r={layer ? 1.5 : 2.6} fill={c} />
            </g>
          ))}
          <circle r={layer ? 2 : 3.2} fill={layer ? "#e2b552" : c} />
        </g>
      ))}
    </svg>
  );
}

function Icon({ name, size = 24 }: { name: IconName; size?: number }) {
  const paths: Record<IconName, React.ReactNode> = {
    arrow: (
      <>
        <path d="M5 12h14" />
        <path d="m15 8 4 4-4 4" />
      </>
    ),
    back: (
      <>
        <path d="m15 18-6-6 6-6" />
      </>
    ),
    bulb: (
      <>
        <path d="M9 18h6" />
        <path d="M10 22h4" />
        <path d="M8.5 14.5A6 6 0 1 1 15.5 14.5C14.6 15.2 14 16.1 14 17h-4c0-.9-.6-1.8-1.5-2.5Z" />
      </>
    ),
    camera: (
      <>
        <path d="M4 8h4l2-2h4l2 2h4v11H4Z" />
        <circle cx="12" cy="13.5" r="3.5" />
      </>
    ),
    check: <path d="m5 12 4 4L19 6" />,
    chevron: <path d="m9 18 6-6-6-6" />,
    cloud: (
      <>
        <path d="M7 18h10a4 4 0 0 0 .4-8 6 6 0 0 0-11.4 2A3.5 3.5 0 0 0 7 18Z" />
      </>
    ),
    droplet: <path d="M12 3s6 7 6 11a6 6 0 1 1-12 0c0-4 6-11 6-11Z" />,
    close: (
      <>
        <path d="M7 7l10 10" />
        <path d="M17 7 7 17" />
      </>
    ),
    clock: (
      <>
        <circle cx="12" cy="12" r="8" />
        <path d="M12 8v4l3 2" />
      </>
    ),
    fan: (
      <>
        <circle cx="12" cy="12" r="2" />
        <path d="M12 10c-1-4 1-7 4-6 2 1 1 5-2 7M14 13c4 1 5 5 2 7-2 1-5-2-4-6M10 13c-3 3-7 2-7-1 0-3 4-4 7-1" />
      </>
    ),
    focus: (
      <>
        <path d="M8 3H5a2 2 0 0 0-2 2v3M16 3h3a2 2 0 0 1 2 2v3M8 21H5a2 2 0 0 1-2-2v-3M16 21h3a2 2 0 0 0 2-2v-3" />
        <circle cx="12" cy="12" r="3" />
      </>
    ),
    home: (
      <>
        <path d="m3 11 9-8 9 8" />
        <path d="M5 10v10h14V10M9 20v-6h6v6" />
      </>
    ),
    info: (
      <>
        <circle cx="12" cy="12" r="9" />
        <path d="M12 16v-4" />
        <circle cx="12" cy="8" r=".8" fill="currentColor" stroke="none" />
      </>
    ),
    hourglass: (
      <>
        <path d="M7 4h10M7 20h10" />
        <path d="M8 4c0 3.6 4 4.4 4 8 0-3.6 4-4.4 4-8" />
        <path d="M8 20c0-3.6 4-4.4 4-8 0 3.6 4 4.4 4 8" />
      </>
    ),
    chip: (
      <>
        <rect x="7" y="7" width="10" height="10" rx="1.5" />
        <rect x="10.5" y="10.5" width="3" height="3" />
        <path d="M10 4v3M14 4v3M10 17v3M14 17v3M4 10h3M4 14h3M17 10h3M17 14h3" />
      </>
    ),
    globe: (
      <>
        <circle cx="12" cy="12" r="9" />
        <path d="M3 12h18" />
        <path d="M12 3c3.4 2.4 3.4 15.6 0 18M12 3c-3.4 2.4-3.4 15.6 0 18" />
      </>
    ),
    lantern: (
      <>
        <path d="M10.5 4a1.5 1.5 0 0 1 3 0" />
        <path d="M8 7.5h8" />
        <path d="M8.8 7.5h6.4l-.7 9.5H9.5Z" />
        <path d="M9.3 17h5.4" />
        <path d="M12 10.2c1 .8 1 2.2 0 3-.9-.8-.9-2.2 0-3Z" fill="currentColor" stroke="none" />
      </>
    ),
    scroll: (
      <>
        <rect x="6" y="4" width="12" height="3.6" rx="1.8" />
        <rect x="6" y="16.4" width="12" height="3.6" rx="1.8" />
        <path d="M7.6 7.6v8.8M16.4 7.6v8.8" />
        <path d="M9.6 11h4.8M9.6 13.4h3.8" />
      </>
    ),
    wrench: (
      <>
        <path d="M14.6 6.1a3.6 3.6 0 0 0-4.8 4.3l-4.9 4.9a1.6 1.6 0 0 0 2.3 2.3l4.9-4.9a3.6 3.6 0 0 0 4.3-4.8l-2.1 2.1-1.9-.2-.2-1.9Z" />
      </>
    ),
    lock: (
      <>
        <rect x="6" y="11" width="12" height="10" rx="2" />
        <path d="M8 11V8a4 4 0 0 1 8 0v3" />
      </>
    ),
    minus: <path d="M5 12h14" />,
    moon: (
      /* crescent + sparkle = Night watch */
      <>
        <path d="M18.5 14.6A7.2 7.2 0 1 1 9.4 5.4 5.8 5.8 0 0 0 18.5 14.6Z" />
        <path d="M17 4l.7 1.8 1.8.7-1.8.7-.7 1.8-.7-1.8-1.8-.7 1.8-.7Z" fill="currentColor" stroke="none" />
      </>
    ),
    music: (
      <>
        <path d="M9 18V6l10-2v12" />
        <circle cx="6" cy="18" r="3" />
        <circle cx="16" cy="16" r="3" />
      </>
    ),
    pause: (
      <>
        <path d="M9 7v10M15 7v10" />
      </>
    ),
    play: <path d="m9 7 8 5-8 5Z" />,
    rain: (
      <>
        <path d="M7 15h10a4 4 0 0 0 .4-8 6 6 0 0 0-11.4 2A3.5 3.5 0 0 0 7 15Z" />
        <path d="M8 18v2M12 17v3M16 18v2" />
      </>
    ),
    plus: (
      <>
        <path d="M12 5v14M5 12h14" />
      </>
    ),
    settings: (
      <>
        <circle cx="12" cy="12" r="3" />
        <path d="M19.4 15a1.7 1.7 0 0 0 .3 1.9l.1.1-2.8 2.8-.1-.1a1.7 1.7 0 0 0-1.9-.3 1.7 1.7 0 0 0-1 1.6v.2h-4V21a1.7 1.7 0 0 0-1-1.6 1.7 1.7 0 0 0-1.9.3l-.1.1L4.2 17l.1-.1a1.7 1.7 0 0 0 .3-1.9A1.7 1.7 0 0 0 3 14H2.8v-4H3a1.7 1.7 0 0 0 1.6-1 1.7 1.7 0 0 0-.3-1.9L4.2 7 7 4.2l.1.1a1.7 1.7 0 0 0 1.9.3A1.7 1.7 0 0 0 10 3V2.8h4V3a1.7 1.7 0 0 0 1 1.6 1.7 1.7 0 0 0 1.9-.3l.1-.1L19.8 7l-.1.1a1.7 1.7 0 0 0-.3 1.9 1.7 1.7 0 0 0 1.6 1h.2v4H21a1.7 1.7 0 0 0-1.6 1Z" />
      </>
    ),
    snow: (
      <>
        <path d="M12 5v14M7 8l10 8M17 8 7 16" />
      </>
    ),
    spark: (
      <>
        <path d="m12 3 1.2 4.1L17 9l-3.8 1.9L12 15l-1.2-4.1L7 9l3.8-1.9L12 3Z" />
        <path d="m18 15 .7 2.3L21 18l-2.3.7L18 21l-.7-2.3L15 18l2.3-.7L18 15Z" />
      </>
    ),
    storm: (
      <>
        <path d="M7 14h10a4 4 0 0 0 .4-8 6 6 0 0 0-11.4 2A3.5 3.5 0 0 0 7 14Z" />
        <path d="m11 14 2 4h-3l2 4" />
      </>
    ),
    sun: (
      <>
        <circle cx="12" cy="12" r="3" />
        <path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4" />
      </>
    ),
    thermometer: (
      <>
        <path d="M14 14.8V5a3 3 0 0 0-6 0v9.8a5 5 0 1 0 6 0Z" />
        <path d="M11 8v9" />
      </>
    ),
    wind: (
      <>
        <path d="M4 9h11a3 3 0 1 0-3-3" />
        <path d="M4 13h14a3 3 0 1 1-3 3" />
        <path d="M4 17h8" />
      </>
    ),
    wifi: (
      /* A messenger snail with signal waves (original art, not the One Piece Den Den Mushi). */
      <>
        <path d="M3.5 17.5h10" />
        <path d="M4 17.5c-1.2 0-1.6-1.3-.4-1.8" />
        <path d="M13.5 17.5c0-2.3 1.2-3.3 3-3.3" />
        <path d="M16.5 14.2v-2.4M18.2 14.6v-2" />
        <path d="M9.5 16.8a4.3 4.3 0 1 0-4.3-4.3 2.8 2.8 0 0 0 2.8 2.8 1.5 1.5 0 0 0 1.5-1.5" />
        <path d="M19.5 9.5a3 3 0 0 1 2.2 2M20.2 7.3a5 5 0 0 1 3 3.2" />
      </>
    ),
  };

  return (
    <svg
      width={size}
      height={size}
      viewBox="0 0 24 24"
      fill="none"
      stroke="currentColor"
      strokeWidth="1.8"
      strokeLinecap="round"
      strokeLinejoin="round"
      aria-hidden="true"
    >
      {paths[name]}
    </svg>
  );
}

type CrewRole = "zoro" | "robin" | "nami" | "brook" | "franky" | "usopp" | "luffy" | "den-den";

function crewFor(id: string): CrewRole {
  if (id === "music") return "brook";
  if (id === "settings" || /^(light|fan|ac|scenes)-/.test(id)) return "franky";
  if (id === "camera" || id.startsWith("camera-")) return "zoro";
  if (id.startsWith("radio-")) return "den-den";
  return "luffy";
}

function CrewGlyph({ role, size = 24 }: { role: CrewRole; size?: number }) {
  const marks: Record<CrewRole, React.ReactNode> = {
    zoro: <><path d="M4 19 18 5M6 5l13 14M3 17l4 4M17 3l4 4" /><path d="M10 16l-2 2M16 10l2-2" /></>,
    robin: <><circle cx="12" cy="12" r="2" /><path d="M12 10V3m2 8 6-5m-6 8 6 5m-8-5v7m-2-7-6 5m6-8L4 6" /></>,
    nami: <><circle cx="12" cy="12" r="8" /><path d="m12 5 3 7-3 7-3-7 3-7Z" /><path d="M12 2v2M12 20v2" /></>,
    brook: <><path d="M9 18V6l10-2v12" /><circle cx="6" cy="18" r="3" /><circle cx="16" cy="16" r="3" /></>,
    franky: <><path d="M19 5a4 4 0 0 1-5 5l-7 7a3 3 0 0 1-4-4l7-7a4 4 0 0 1 5-5l-3 3 3 3 4-2Z" /></>,
    usopp: <><path d="M3 14 15 5l4 4-12 9-4-4Z" /><path d="m16 10 3 3M4 18l3 3" /><circle cx="18" cy="5" r="2" /></>,
    luffy: <><path d="M5 13c.5-5 3-8 7-8s6.5 3 7 8" /><path d="M3 14c3 3 15 3 18 0M6 12h12" /><path d="M12 18v4M10 20h4" /></>,
    "den-den": <><path d="M5 17a7 7 0 0 1 14 0v3H5v-3Z" /><path d="M8 8 6 3M16 8l2-5" /><circle cx="6" cy="3" r="1" /><circle cx="18" cy="3" r="1" /><path d="M9 16h6" /></>,
  };
  return <svg width={size} height={size} viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.8" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true">{marks[role]}</svg>;
}

/* Crew menu (wanted-poster cards). Each tile is a crew member; tapping opens that app. */
const CREW_MENU = [
  { app: "focus", name: "Focus", bounty: "320", role: "robin" as CrewRole },
  { app: "weather", name: "Weather", bounty: "180", role: "nami" as CrewRole },
  { app: "settings", name: "Settings", bounty: "93", role: "franky" as CrewRole },
  { app: "camera-setup", name: "Camera", bounty: "210", role: "zoro" as CrewRole },
  { app: "room", name: "Room", bounty: "150", role: "luffy" as CrewRole },
  { app: "music", name: "Music", bounty: "88", role: "brook" as CrewRole },
];
const CREW_POS = [
  { dx: "150px", dy: "104px", r: "-2deg" },
  { dx: "0px", dy: "104px", r: "1.5deg" },
  { dx: "-150px", dy: "104px", r: "-1.5deg" },
  { dx: "150px", dy: "-104px", r: "2deg" },
  { dx: "0px", dy: "-104px", r: "-2deg" },
  { dx: "-150px", dy: "-104px", r: "1.5deg" },
];
function SkullMark() {
  return (
    <svg viewBox="0 0 24 24" width="15" height="15" fill="none" stroke="#9b7146" strokeWidth="1.6" aria-hidden="true">
      <circle cx="12" cy="10" r="6" fill="#efe0b6" />
      <circle cx="9.6" cy="9.5" r="1.4" fill="#6b4f2a" stroke="none" />
      <circle cx="14.4" cy="9.5" r="1.4" fill="#6b4f2a" stroke="none" />
      <path d="M9 16h6M12 13v4" strokeLinecap="round" />
    </svg>
  );
}
function SunMini() {
  return (
    <svg width="17" height="17" viewBox="0 0 24 24" fill="none" stroke="#ffd98a" strokeWidth="2.2" strokeLinecap="round" aria-hidden="true">
      <circle cx="12" cy="12" r="5" fill="#f2b84b" stroke="#ffd98a" />
      <path d="M12 1v2.5M12 20.5V23M1 12h2.5M20.5 12H23M4 4l1.8 1.8M18.2 18.2 20 20M20 4l-1.8 1.8M5.8 18.2 4 20" />
    </svg>
  );
}

/* Original cartoon caravel for the full-screen timer: stubby teal hull, big patched orange sail,
   fox figurehead, lookout basket, striped pennant. Thick outline + two-tone cel shading. */
function FoxCaravel({ asGroup = false }: { asGroup?: boolean }) {
  const ink = "#1b2a3a";
  const art = (
    <g stroke={ink} strokeWidth="3" strokeLinejoin="round" strokeLinecap="round">
      {/* back mast + sail */}
      <path d="M48 30 V92" fill="none" strokeWidth="3.6" />
      <path d="M32 40 Q48 34 62 40 Q66 56 62 72 Q48 68 32 72 Q27 56 32 40 Z" fill="#fff1d6" />
      <path d="M48 37 Q56 37 62 40 Q66 56 62 72 Q56 70 48 70 Z" fill="#f2d9ad" stroke="none" />
      <path d="M32 40 Q48 34 62 40 Q66 56 62 72 Q48 68 32 72 Q27 56 32 40 Z" fill="none" />
      <path d="M33 56 Q48 52 63 56" fill="none" stroke="#e2574a" strokeWidth="5" />
      <path d="M33 56 Q48 52 63 56" fill="none" strokeWidth="1.4" />
      {/* main mast, crow's nest, pennant */}
      <path d="M86 8 V94" fill="none" strokeWidth="4" />
      <path d="M75 20 H97 L94 30 H78 Z" fill="#c9884a" />
      <path d="M78 25 H94" fill="none" strokeWidth="1.6" />
      <path d="M86 3 Q100 4 110 9 Q100 12 86 13 Z" fill="#fff4dc" />
      <path d="M93 4.4 V12 M101 6.4 V10.6" stroke="#e2574a" strokeWidth="3" />
      {/* main sail: billowing, striped */}
      <path d="M64 34 Q86 26 110 34 Q120 56 110 80 Q86 74 64 80 Q56 56 64 34 Z" fill="#ffd27a" />
      <path d="M76 31 Q80 56 76 78 L88 76 Q92 54 88 29 Z" fill="#f39a3d" stroke="none" />
      <path d="M98 30 Q104 54 100 77 L110 80 Q120 56 110 34 Z" fill="#f39a3d" stroke="none" />
      <path d="M64 34 Q86 26 110 34 Q120 56 110 80 Q86 74 64 80 Q56 56 64 34 Z" fill="none" />
      <path d="M70 40 Q74 52 70 64" fill="none" stroke="#fff8e6" strokeWidth="3" opacity=".8" />
      {/* hull: round, two-tone, railing */}
      <path d="M12 86 H128 Q138 86 140 78 L134 102 Q128 118 108 118 H38 Q20 118 14 104 Z" fill="#33b3aa" />
      <path d="M16 104 Q22 116 38 118 H108 Q128 118 134 102 L136 96 Q76 106 14 96 Z" fill="#1f8079" stroke="none" />
      <path d="M12 86 H128 Q138 86 140 78 L134 102 Q128 118 108 118 H38 Q20 118 14 104 Z" fill="none" />
      <path d="M14 92 H136" fill="none" stroke="#fff4dc" strokeWidth="5" />
      <path d="M14 92 H136" fill="none" strokeWidth="1.4" />
      <path d="M14 86 V78 H130 V86" fill="none" strokeWidth="2.4" />
      <path d="M26 78 V86 M40 78 V86 M54 78 V86 M68 78 V86 M82 78 V86 M96 78 V86 M110 78 V86 M122 78 V86" strokeWidth="2" />
      <path d="M22 99 Q60 104 128 99" fill="none" stroke="#7fe0d4" strokeWidth="2.4" opacity=".7" />
      <circle cx="44" cy="106" r="4.4" fill="#fff4dc" strokeWidth="2.4" />
      <circle cx="68" cy="107" r="4.4" fill="#fff4dc" strokeWidth="2.4" />
      <circle cx="92" cy="107" r="4.4" fill="#fff4dc" strokeWidth="2.4" />
      <circle cx="116" cy="105" r="4.4" fill="#fff4dc" strokeWidth="2.4" />
      {/* stern lantern */}
      <path d="M14 78 V68" fill="none" strokeWidth="2.2" />
      <rect x="9" y="58" width="10" height="11" rx="2" fill="#ffd27a" strokeWidth="2.2" />
      {/* fox figurehead with scarf */}
      <path d="M134 80 Q138 64 150 64 Q156 70 150 78 Q148 88 138 90 Z" fill="#f08a3c" />
      <path d="M139 67 L136 55 L145 63 Z" fill="#f08a3c" />
      <path d="M147 64 L149 54 L153 65 Z" fill="#f08a3c" />
      <path d="M142 77 Q148 82 154 72 Q150 70 146 74 Z" fill="#fff4dc" strokeWidth="2" />
      <circle cx="145" cy="70" r="1.6" fill={ink} stroke="none" />
      <circle cx="154.5" cy="71" r="1.6" fill={ink} stroke="none" />
      <path d="M135 84 Q142 88 148 84 L146 92 L140 89 Z" fill="#e2574a" strokeWidth="2" />
    </g>
  );
  if (asGroup) return <g className="fox-caravel-group">{art}</g>;
  return (
    <svg className="fox-caravel" viewBox="0 0 160 124" aria-hidden="true">
      {art}
    </svg>
  );
}

/* Original hand-inked sea chart for the full-screen timer. Port -> three invented islands -> harbour,
   one leg per focus session; the ship marker travels the current leg as the timer runs. */
const CHART_STOPS = [
  { x: 58, y: 412, name: "Port" },
  { x: 158, y: 336, name: "Lantern Isle" },
  { x: 288, y: 382, name: "Teacup Rock" },
  { x: 366, y: 282, name: "Whistle Key" },
  { x: 300, y: 206, name: "Home Harbour" },
];
const CHART_CTRL = [
  { x: 84, y: 344 },
  { x: 226, y: 322 },
  { x: 362, y: 360 },
  { x: 380, y: 216 },
];
function chartPoint(leg: number, t: number) {
  const a = CHART_STOPS[leg];
  const c = CHART_CTRL[leg];
  const b = CHART_STOPS[leg + 1];
  const u = 1 - t;
  return { x: u * u * a.x + 2 * u * t * c.x + t * t * b.x, y: u * u * a.y + 2 * u * t * c.y + t * t * b.y };
}

function InkIsland({ x, y, size = 1, palm = true }: { x: number; y: number; size?: number; palm?: boolean }) {
  return (
    <g transform={`translate(${x} ${y}) scale(${size})`} className="ink-island">
      <path className="isl-shore" d="M-34 6 Q-30 -10 -10 -14 Q8 -22 24 -12 Q38 -6 34 8 Q20 16 0 14 Q-24 18 -34 6 Z" />
      <path className="isl-land" d="M-26 4 Q-22 -6 -8 -9 Q8 -15 20 -7 Q28 -2 25 6 Q12 11 -2 9 Q-18 12 -26 4 Z" />
      {palm && (
        <g className="isl-palm">
          <path d="M2 -6 Q4 -20 0 -30" />
          <path d="M0 -30 Q-10 -34 -16 -28 M0 -30 Q10 -36 16 -29 M0 -30 Q-4 -40 -12 -40 M0 -30 Q6 -40 13 -40" />
        </g>
      )}
    </g>
  );
}

function VoyageMap({ leg, sailed }: { leg: number; sailed: number }) {
  const ship = chartPoint(leg, sailed);
  const segment = (i: number, from = 0, to = 1) => {
    const steps = 24;
    const pts = Array.from({ length: steps + 1 }, (_, k) => chartPoint(i, from + ((to - from) * k) / steps));
    return "M" + pts.map((p) => `${p.x.toFixed(1)} ${p.y.toFixed(1)}`).join(" L");
  };
  return (
    <svg className="voyage-map" viewBox="0 0 480 480" aria-hidden="true">
      <defs>
        <radialGradient id="map-paper" cx="50%" cy="45%" r="75%">
          <stop offset="0%" stopColor="#fbefcf" />
          <stop offset="70%" stopColor="#efd9a6" />
          <stop offset="100%" stopColor="#c99a5a" />
        </radialGradient>
      </defs>
      <rect width="480" height="480" fill="url(#map-paper)" />
      <g className="map-grid">
        {[80, 160, 240, 320, 400].map((v) => (
          <g key={v}><path d={`M${v} 0 V480`} /><path d={`M0 ${v} H480`} /></g>
        ))}
      </g>
      <g className="map-waves">
        {[[40, 220], [110, 250], [210, 230], [430, 300], [250, 420], [380, 420], [130, 450], [450, 190], [30, 300]].map(([x, y], i) => (
          <path key={i} d={`M${x} ${y} q6 -6 12 0 t12 0`} />
        ))}
      </g>
      {/* sea-serpent doodle */}
      <g className="map-serpent" transform="translate(28 214)">
        <path d="M0 20 q10 -24 20 0 q10 24 20 0 q10 -24 20 0" />
        <path d="M60 20 q8 -20 18 -14 q8 6 0 14" />
        <circle cx="72" cy="8" r="1.8" />
        <path d="M-6 26 q12 6 24 0 M34 26 q12 6 24 0" className="splash" />
      </g>
      {/* compass rose */}
      <g className="map-compass" transform="translate(420 412)">
        <circle r="34" />
        <circle r="26" className="inner" />
        <path d="M0 -40 L6 -6 L0 0 L-6 -6 Z" className="n" />
        <path d="M0 40 L6 6 L0 0 L-6 6 Z" />
        <path d="M-40 0 L-6 -6 L0 0 L-6 6 Z" />
        <path d="M40 0 L6 -6 L0 0 L6 6 Z" />
        <text y="-44">N</text>
      </g>
      {/* islands */}
      <InkIsland x={158} y={336} size={0.95} />
      <InkIsland x={288} y={382} size={0.8} palm={false} />
      <InkIsland x={366} y={282} size={0.9} />
      <g className="map-port" transform="translate(58 412)">
        <path d="M-18 10 H18 V2 H-18 Z" /><path d="M-12 2 V-14 L0 -22 L12 -14 V2" /><path d="M-4 2 V-6 H4 V2" />
      </g>
      <g className="map-harbour" transform="translate(300 206)">
        <path d="M-10 14 H10 L6 -18 H-6 Z" /><path d="M-8 -18 H8 L0 -28 Z" className="lamp" /><circle cy="-23" r="3" className="glow" />
      </g>
      {/* route: done legs solid, current leg partly, rest dotted */}
      {[0, 1, 2, 3].map((i) => (
        <path key={`r${i}`} className="map-route-ahead" d={segment(i)} />
      ))}
      {[0, 1, 2, 3].filter((i) => i < leg).map((i) => (
        <path key={`d${i}`} className="map-route-done" d={segment(i)} />
      ))}
      {sailed > 0 && <path className="map-route-done" d={segment(leg, 0, sailed)} />}
      {/* stop labels */}
      {CHART_STOPS.map((stop, i) => (
        <g key={stop.name} className={`map-stop ${i <= leg ? "reached" : ""} ${i === leg + 1 ? "next" : ""}`}>
          <circle cx={stop.x} cy={stop.y} r="5" />
          <text x={stop.x + (i === 4 ? -58 : 0)} y={stop.y + (i === 0 ? 24 : i === 4 ? 4 : 28)} textAnchor="middle">{stop.name}</text>
        </g>
      ))}
      <text className="map-x" x={CHART_STOPS[4].x + 20} y={CHART_STOPS[4].y + 8}>X</text>
      {/* ship marker */}
      <g className="map-ship" transform={`translate(${ship.x.toFixed(1)} ${ship.y.toFixed(1)})`}>
        <ellipse className="map-ship-shadow" cx="0" cy="10" rx="18" ry="4" />
        <g className="map-ship-bob">
          <g transform="translate(-40 -56) scale(.52)">
            <FoxCaravel asGroup />
          </g>
        </g>
      </g>
    </svg>
  );
}

type VoyageGlyphKind = "sail" | "anchor-down" | "anchor-up" | "again";

/* Original nautical action icons for the Focus start button (24px grid, 2px stroke). */
function VoyageGlyph({ kind, size = 22 }: { kind: VoyageGlyphKind; size?: number }) {
  const anchor = (
    <>
      <circle cx="12" cy="5" r="1.8" />
      <path d="M12 7v12M8.5 10h7M5 14.5c.6 3 3.4 4.8 7 4.8s6.4-1.8 7-4.8M5 14.5l-1.5 1.5M5 14.5l1.8.9M19 14.5l1.5 1.5M19 14.5l-1.8.9" />
    </>
  );
  const marks: Record<VoyageGlyphKind, React.ReactNode> = {
    sail: (
      <>
        <path d="M12 3v14" />
        <path d="M11 4.5 5 15h6Z" fill="currentColor" fillOpacity=".25" />
        <path d="M13 6.5 18 15h-5Z" fill="currentColor" fillOpacity=".25" />
        <path d="M3.5 17.5h17l-2.5 3H6Z" />
      </>
    ),
    "anchor-down": anchor,
    "anchor-up": (
      <>
        <g transform="translate(-2.5 1.5) scale(.82)">{anchor}</g>
        <path d="M19 12V4M16.2 6.8 19 4l2.8 2.8" />
      </>
    ),
    again: (
      <>
        <path d="M19.5 12a7.5 7.5 0 1 1-2.2-5.3" />
        <path d="M17.6 2.8v4.1h-4.1" />
        <path d="M9.6 12.9 12 8.8v6.4M14.6 13.6H9.4" />
      </>
    ),
  };
  return (
    <svg width={size} height={size} viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true">
      {marks[kind]}
    </svg>
  );
}

type KeyboardMode = "lc" | "uc" | "spec";
type KeyboardIcon = "bksp" | "enter" | "kb" | "left" | "right" | "ok" | "close";
type KeyboardAction = "ok" | "uc" | "lc" | "spec";
type KeyboardKey = {
  label?: string;
  icon?: KeyboardIcon;
  w: number;
  special?: boolean;
  action?: KeyboardAction;
};

function KeyboardGlyph({ icon }: { icon: KeyboardIcon }) {
  const paths: Record<KeyboardIcon, React.ReactNode> = {
    bksp: <path d="M19 6H8l-6 6 6 6h11a2 2 0 0 0 2-2V8a2 2 0 0 0-2-2Zm-3 9-4-4m0 4 4-4" />,
    enter: <path d="M19 6v6H7m3-3-3 3 3 3" />,
    kb: (
      <>
        <rect x="3" y="7" width="18" height="12" rx="2" />
        <path d="M7 11h.01M11 11h.01M15 11h.01M7 15h10" />
      </>
    ),
    left: <path d="m14 7-5 5 5 5" />,
    right: <path d="m10 7 5 5-5 5" />,
    ok: <path d="m5 12 4 4L19 6" />,
    close: <path d="M7 7l10 10M17 7 7 17" />,
  };
  return (
    <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.8" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true">
      {paths[icon]}
    </svg>
  );
}

const letter = (label: string, w = 4): KeyboardKey => ({ label, w });
const specKey = (label: string, w: number, action?: KeyboardAction): KeyboardKey => ({
  label,
  w,
  special: true,
  action,
});
const iconKey = (icon: KeyboardIcon, w: number, action?: KeyboardAction): KeyboardKey => ({
  icon,
  w,
  special: true,
  action,
});

const keyboardMaps: Record<KeyboardMode, KeyboardKey[][]> = {
  lc: [
    [specKey("1#", 5, "spec"), ..."qwertyuiop".split("").map((key) => letter(key)), iconKey("bksp", 7)],
    [specKey("ABC", 6, "uc"), ..."asdfghjkl".split("").map((key) => letter(key, 3)), iconKey("enter", 7)],
    [specKey("_", 1), specKey("-", 1), ..."zxcvbnm".split("").map((key) => letter(key, 1)), specKey(".", 1), specKey(",", 1), specKey(":", 1)],
    [iconKey("kb", 2, "ok"), iconKey("left", 2), letter(" ", 6), iconKey("right", 2), iconKey("ok", 2, "ok")],
  ],
  uc: [
    [specKey("1#", 5, "spec"), ..."QWERTYUIOP".split("").map((key) => letter(key)), iconKey("bksp", 7)],
    [specKey("abc", 6, "lc"), ..."ASDFGHJKL".split("").map((key) => letter(key, 3)), iconKey("enter", 7)],
    [specKey("_", 1), specKey("-", 1), ..."ZXCVBNM".split("").map((key) => letter(key, 1)), specKey(".", 1), specKey(",", 1), specKey(":", 1)],
    [iconKey("close", 2, "ok"), iconKey("left", 2), letter(" ", 6), iconKey("right", 2), iconKey("ok", 2, "ok")],
  ],
  spec: [
    [..."1234567890".split("").map((key) => letter(key, 1)), iconKey("bksp", 2)],
    [specKey("abc", 2, "lc"), ..."+&/*=%!?#<>".split("").map((key) => letter(key, 1))],
    [..."\\@$(){}[];\"'".split("").map((key) => letter(key, 1))],
    [iconKey("kb", 2, "ok"), iconKey("left", 2), letter(" ", 6), iconKey("right", 2), iconKey("ok", 2, "ok")],
  ],
};

function DeskKeyboard({ onClose }: { onClose: () => void }) {
  const [mode, setMode] = useState<KeyboardMode>("lc");

  const onKey = (key: KeyboardKey) => {
    if (key.action === "ok") {
      onClose();
      return;
    }
    if (key.action === "uc" || key.action === "lc" || key.action === "spec") {
      setMode(key.action);
    }
  };

  return (
    <div className="desk-keyboard" aria-label="On-screen keyboard">
      {keyboardMaps[mode].map((row, rowIndex) => (
        <div className="desk-keyboard-row" key={rowIndex}>
          {row.map((key, keyIndex) => (
            <button
              type="button"
              key={`${rowIndex}-${keyIndex}`}
              className={key.special ? "desk-keyboard-special" : undefined}
              style={{ flex: key.w }}
              onClick={() => onKey(key)}
            >
              {key.icon ? <KeyboardGlyph icon={key.icon} /> : key.label === " " ? "\u00a0" : key.label}
            </button>
          ))}
        </div>
      ))}
    </div>
  );
}

const pad = (value: number) => String(value).padStart(2, "0");
const wifiNetworks = [
  { name: "Desk Network", signal: "Strong", open: false },
  { name: "Home 5G", signal: "Strong", open: false },
  { name: "Studio Guest", signal: "Good", open: false },
  { name: "Cafe Open", signal: "Fair", open: true },
];
const supportedButtons = [
  { id: "camera", label: "Camera", description: "View a camera stream", icon: "camera" },
  { id: "light", label: "Light", description: "Toggle your desk light", icon: "bulb" },
  { id: "fan", label: "Fan", description: "Control room air flow", icon: "fan" },
  { id: "ac", label: "AC", description: "Set room temperature", icon: "thermometer" },
  { id: "radio", label: "Radio", description: "Open your desk radio", icon: "play" },
  { id: "scenes", label: "Scenes", description: "Run room automations", icon: "spark" },
] as const satisfies ReadonlyArray<{
  id: string;
  label: string;
  description: string;
  icon: IconName;
}>;
function weatherIconFor(code: number): IconName {
  if (code === 0 || code === 1) return "sun";
  if (code === 2 || code === 3) return "cloud";
  if (code >= 71 && code <= 77) return "snow";
  if (code >= 95) return "storm";
  if (code >= 51) return "rain";
  return "cloud";
}

function weatherKindFor(code: number): "sun" | "cloud" | "rain" | "storm" | "snow" {
  return weatherIconFor(code) as "sun" | "cloud" | "rain" | "storm" | "snow";
}

function weatherScreenKind(
  live: boolean,
  place: string,
  code: number,
): "sun" | "cloud" | "rain" | "storm" | "snow" | "none" {
  if (!place) {
    return "none";
  }
  if (!live) {
    return "cloud";
  }
  return weatherKindFor(code);
}

const weatherKindLabel: Record<ReturnType<typeof weatherKindFor>, string> = {
  sun: "Clear",
  cloud: "Partly cloudy",
  rain: "Rain",
  storm: "Storm",
  snow: "Snow",
};

const weatherWeekdayName: Record<(typeof weatherWeek)[number]["day"], string> = {
  SAT: "Saturday",
  SUN: "Sunday",
  MON: "Monday",
  TUE: "Tuesday",
  WED: "Wednesday",
  THU: "Thursday",
  FRI: "Friday",
};

const weatherWeek = [
  { day: "MON", high: 30, low: 22, code: 61 },
  { day: "TUE", high: 29, low: 21, code: 80 },
  { day: "WED", high: 28, low: 20, code: 95 },
  { day: "THU", high: 27, low: 19, code: 0 },
  { day: "FRI", high: 26, low: 18, code: 73 },
  { day: "SAT", high: 32, low: 24, code: 2 },
  { day: "SUN", high: 31, low: 23, code: 3 },
] as const;

function mondayFirstIndex(jsWeekday: number): number {
  return (jsWeekday + 6) % 7;
}

const weatherGeoHits = [
  { name: "Ho Chi Minh City", meta: "Vietnam" },
  { name: "Hanoi", meta: "Vietnam" },
  { name: "Da Nang", meta: "Vietnam" },
] as const;

const timeoutOptions = [
  ["2 min", "Best for saving power"],
  ["5 min", "Short idle time"],
  ["10 min", "Recommended"],
  ["30 min", "Keep controls visible"],
  ["Never", "Display always stays on"],
] as const;

const idleTimeoutOptions = [
  ["2 min", "Quick glanceable weather"],
  ["5 min", "Short unused time"],
  ["10 min", "Recommended"],
  ["30 min", "Stay on the last screen"],
  ["Never", "Do not show idle weather"],
] as const;

/* Original cartoon ship's barometer for the weather screen: brass case with an ink outline,
   parchment face marked STORMY - RAIN - CHANGE - FAIR - V.DRY, and a needle that points at
   the current conditions (no needle when there is no live forecast). */
function WxBarometer({ kind }: { kind: ReturnType<typeof weatherKindFor> | null }) {
  const angle = kind === null ? 0 : { storm: -56, rain: -28, snow: -28, cloud: 0, sun: 56 }[kind];
  const marks = [["STORM", -56], ["CHANGE", 0], ["FAIR", 56]] as const;
  return (
    <svg className="wx-barometer" viewBox="0 0 150 150" aria-label="Barometer">
      <defs>
        <radialGradient id="wx-baro-face" cx="45%" cy="38%" r="70%">
          <stop offset="0" stopColor="#fffbec" />
          <stop offset="1" stopColor="#efe0bb" />
        </radialGradient>
      </defs>
      <circle cx="78" cy="80" r="66" fill="#142536" />
      <circle cx="75" cy="75" r="66" fill="#d9a54a" stroke="#142536" strokeWidth="4" />
      <circle cx="75" cy="75" r="58" fill="#f1cf7a" stroke="#a8782c" strokeWidth="2" />
      <circle cx="75" cy="75" r="52" fill="url(#wx-baro-face)" stroke="#142536" strokeWidth="3" />
      {[-70, -56, -42, -28, -14, 0, 14, 28, 42, 56, 70].map((a) => (
        <line key={a} x1="75" y1="26" x2="75" y2={a % 28 === 0 ? 33 : 30} stroke="#142536" strokeWidth={a % 28 === 0 ? 2.4 : 1.4} strokeLinecap="round" transform={`rotate(${a} 75 75)`} />
      ))}
      <text x="75" y="104" textAnchor="middle" fontFamily="Fredoka, sans-serif" fontWeight="700" fontSize="8" fill="#a8543e" letterSpacing="1.5">BAROMETER</text>
      {kind !== null && (
        <g className="wx-baro-needle" style={{ transform: `rotate(${angle}deg)` }}>
          <path d="M75 30 L80 75 L75 84 L70 75 Z" fill="#183f52" stroke="#142536" strokeWidth="1.5" strokeLinejoin="round" />
          <path d="M75 30 L77.5 60 L72.5 60 Z" fill="#d65b42" />
        </g>
      )}
      <circle cx="75" cy="75" r="7" fill="#f1cf7a" stroke="#142536" strokeWidth="3" />
      {marks.map(([m, a]) => (
        <text key={m} x="75" y="45" textAnchor="middle" fontFamily="Fredoka, sans-serif" fontWeight="700" fontSize="9" fill={a < 0 ? "#a8432f" : "#183f52"} stroke="#fbf1d6" strokeWidth="3" paintOrder="stroke" transform={`rotate(${a} 75 75)`}>{m}</text>
      ))}
      {[[75, 14], [136, 75], [75, 136], [14, 75]].map(([x, y]) => (
        <circle key={`${x}-${y}`} cx={x} cy={y} r="3" fill="#fff1c2" stroke="#142536" strokeWidth="1.5" />
      ))}
    </svg>
  );
}

function WeatherForecastView({
  live,
  place,
  dayIndex,
  onDayIndex,
  night,
}: {
  live: boolean;
  place: string;
  dayIndex: number;
  onDayIndex: (index: number) => void;
  night: boolean;
}) {
  return (
    <>
      {/* bold cel-shaded sea scene (original): sun or moon, outlined clouds, our fox-figurehead
          ship on the horizon, chunky waves, manga rain streaks and lightning flashes */}
      <div className="wx-scene" aria-hidden="true">
        <i className="wx-sun" />
        <i className="wx-moon" />
        <i className="wx-stars" />
        <i className="wx-cloud c1" />
        <i className="wx-cloud c2" />
        <i className="wx-cloud c3" />
        <svg className="wx-waves back" viewBox="0 0 480 40" preserveAspectRatio="none">
          <path d="M0 18 Q20 6 40 18 T80 18 T120 18 T160 18 T200 18 T240 18 T280 18 T320 18 T360 18 T400 18 T440 18 T480 18 V40 H0Z" />
        </svg>
        <div className="wx-ship">
          <FoxCaravel />
        </div>
        <svg className="wx-waves front" viewBox="0 0 480 40" preserveAspectRatio="none">
          <path d="M0 16 Q15 4 30 16 T60 16 T90 16 T120 16 T150 16 T180 16 T210 16 T240 16 T270 16 T300 16 T330 16 T360 16 T390 16 T420 16 T450 16 T480 16 V40 H0Z" />
        </svg>
        <i className="wx-rain" />
        <i className="wx-flash" />
      </div>
      <div className="weather-hero">
        <div className="weather-hero-top">
          <div>
            <h2>{place || "No city set"}</h2>
            <span>
              {place
                ? live
                  ? `${weatherWeekdayName[weatherWeek[dayIndex].day]} - ${weatherKindLabel[weatherKindFor(weatherWeek[dayIndex].code)]}`
                  : "--"
                : "Open Settings to set a city"}
            </span>
          </div>
          <strong>{live ? `+${weatherWeek[dayIndex].high}°` : "--"}</strong>
        </div>
        <div className="weather-hero-mid">
          <ul className="weather-stats">
            <li>
              <Icon name="droplet" size={18} />
              <span>{live ? "70%" : "--"}</span>
            </li>
            <li>
              <Icon name="wind" size={18} />
              <span>{live ? "12 km/h" : "--"}</span>
            </li>
            <li>
              <Icon name="thermometer" size={18} />
              <span>{live ? "Feels 34°" : "Feels --"}</span>
            </li>
          </ul>
          <WxBarometer kind={live && place ? weatherKindFor(weatherWeek[dayIndex].code) : null} />
        </div>
      </div>
      <svg className="wx-rope" viewBox="0 0 436 24" preserveAspectRatio="none" aria-hidden="true">
        <path d="M2 4 Q34 20 64 6 Q95 20 126 6 Q157 20 188 6 Q219 20 250 6 Q281 20 312 6 Q343 20 374 6 Q405 20 434 4" />
      </svg>
      <div className="weather-days" aria-label="Seven-day forecast">
        {weatherWeek.map((row, index) => (
          <button
            className={`weather-day${index === mondayFirstIndex(new Date().getDay()) ? " is-today" : ""}`}
            key={row.day}
            type="button"
            onClick={() => onDayIndex(index)}
          >
            <Icon name={live ? weatherIconFor(row.code) : "cloud"} size={22} />
            <span>{row.day}</span>
            <b>{live ? `+${row.high}°` : "--"}</b>
            <small>{live ? `${row.low}°` : "--"}</small>
          </button>
        ))}
      </div>
    </>
  );
}

type SupportedButtonId = (typeof supportedButtons)[number]["id"];
type AddedButton = { instanceId: number; type: SupportedButtonId; active: boolean; label?: string };

function screenFromHash(): string {
  if (typeof window === "undefined") {
    return "home";
  }
  const hash = window.location.hash.replace(/^#/, "");
  if (hash === "idle-weather-night") {
    return "idle-weather";
  }
  if (
    hash === "weather-rain" ||
    hash === "weather-storm" ||
    hash === "weather-empty" ||
    hash === "weather"
  ) {
    return "weather";
  }
  const previewScreens = [
    "idle-weather", "sleep-settings", "idle-timeout", "sleep-timeout", "weather-settings",
    "camera-setup", "camera-view", "focus", "focus-settings", "room", "music", "settings", "crew",
    "wifi-settings", "panel-info", "add",
  ];
  if (hash === "focus-full") {
    return "focus";
  }
  if (previewScreens.includes(hash)) {
    return hash;
  }
  return "home";
}

function hashWantsRain(): boolean {
  if (typeof window === "undefined") {
    return false;
  }
  return window.location.hash.replace(/^#/, "") === "weather-rain";
}

function hashWantsStorm(): boolean {
  if (typeof window === "undefined") {
    return false;
  }
  return window.location.hash.replace(/^#/, "") === "weather-storm";
}

function hashWantsEmptyCity(): boolean {
  if (typeof window === "undefined") {
    return false;
  }
  return window.location.hash.replace(/^#/, "") === "weather-empty";
}

function hashWantsNight(): boolean {
  if (typeof window === "undefined") {
    return false;
  }
  return window.location.hash.replace(/^#/, "") === "idle-weather-night";
}

export default function App() {
  const [screen, setScreen] = useState(screenFromHash);
  const [page, setPage] = useState(0);
  const [now, setNow] = useState(new Date());
  const [seconds, setSeconds] = useState(25 * 60);
  const [running, setRunning] = useState(false);
  const [sessionLength, setSessionLength] = useState(25);
  const [focusTab, setFocusTab] = useState<"timer" | "today" | "week">("timer");
  const [completedSessions, setCompletedSessions] = useState(5);
  const [cameraHelp, setCameraHelp] = useState(false);
  const [trackedMinutes, setTrackedMinutes] = useState(125);
  const [dailyGoal, setDailyGoal] = useState(150);
  const [autoBreak, setAutoBreak] = useState(true);
  const [focusSceneArt, setFocusSceneArt] = useState(false);
  const [focusFullMode, setFocusFullMode] = useState(
    () => typeof window !== "undefined" && window.location.hash === "#focus-full",
  );
  const [lastFocusInteraction, setLastFocusInteraction] = useState(Date.now());
  const [lights, setLights] = useState(true);
  const [fan, setFan] = useState(false);
  const [temperature, setTemperature] = useState(23);
  const [playing, setPlaying] = useState(false);
  const [brightness, setBrightness] = useState(74);
  const [wifiNetwork, setWifiNetwork] = useState("Desk Network");
  const [wifiPassword, setWifiPassword] = useState("");
  const [wifiConnected, setWifiConnected] = useState(true);
  const [wifiSaved, setWifiSaved] = useState<string[]>(["Desk Network"]);
  const [wifiPasswordSsid, setWifiPasswordSsid] = useState<string | null>(null);
  const [wifiSetupSsid, setWifiSetupSsid] = useState<string | null>(null);
  const [wifiScanning, setWifiScanning] = useState(false);
  const wifiLongPress = useRef<{ timer: number | null; fired: boolean }>({
    timer: null,
    fired: false,
  });
  const [sleepAfter, setSleepAfter] = useState("10 min");
  const [idleAfter, setIdleAfter] = useState("Never");
  const [nightDim, setNightDim] = useState(true);
  const [addedButtons, setAddedButtons] = useState<AddedButton[]>([]);
  const [selectedButtonType, setSelectedButtonType] = useState<SupportedButtonId>("light");
  const [cameraName, setCameraName] = useState("Office camera");
  const [viewCameraName, setViewCameraName] = useState("Camera");
  const [cameraConfigured, setCameraConfigured] = useState(false);
  const [cameraTestStatus, setCameraTestStatus] = useState("");
  const [weatherPlace, setWeatherPlace] = useState(
    hashWantsEmptyCity() ? "" : "Ho Chi Minh City",
  );
  const [weatherQuery, setWeatherQuery] = useState("");
  const [weatherHits, setWeatherHits] = useState<(typeof weatherGeoHits)[number][]>([]);
  const [weatherDayIndex, setWeatherDayIndex] = useState(
    hashWantsStorm()
      ? 2
      : hashWantsRain()
        ? 0
        : mondayFirstIndex(new Date().getDay()),
  );
  const [weatherNight, setWeatherNight] = useState(hashWantsNight);
  const [deskKeyboardOpen, setDeskKeyboardOpen] = useState(false);
  const [launcherOrder, setLauncherOrder] = useState(["focus", "weather", "settings", "camera"]);
  const [editMode, setEditMode] = useState(false);
  const [pendingDeleteId, setPendingDeleteId] = useState<number | null>(null);
  const [draggingAppId, setDraggingAppId] = useState<string | null>(null);
  const [dragPoint, setDragPoint] = useState<{ x: number; y: number } | null>(null);
  const carousel = useRef<HTMLDivElement>(null);
  const dragStart = useRef<{ x: number; scrollLeft: number } | null>(null);
  const didDrag = useRef(false);
  const suppressClickUntil = useRef(0);
  const nextAddedButtonId = useRef(1);
  /* Swipe back: drag right from the left edge of any screen that has a title bar. */
  const backRef = useRef<(() => void) | null>(null);
  const swipe = useRef<{ id: number; x0: number; dx: number } | null>(null);
  const [swipeDx, setSwipeDx] = useState(0);
  const [swipeSettling, setSwipeSettling] = useState(false);
  /* true right after a swipe back: the screen is already in view, so it skips its entry animation */
  const [noEnter, setNoEnter] = useState(false);
  const [edgeHintsLeft, setEdgeHintsLeft] = useState(3);
  const [crewIdx, setCrewIdx] = useState(0);
  const appPressTimer = useRef<number | null>(null);
  const appPressOrigin = useRef<{ x: number; y: number } | null>(null);
  const lastDragPageChange = useRef(0);
  const lastAppReorder = useRef(0);

  useEffect(() => {
    const clock = window.setInterval(() => setNow(new Date()), 1000);
    return () => window.clearInterval(clock);
  }, []);

  useEffect(() => {
    if (!wifiScanning) {
      return;
    }
    const timer = window.setTimeout(() => setWifiScanning(false), 2000);
    return () => window.clearTimeout(timer);
  }, [wifiScanning]);

  useEffect(() => {
    if (!running) return;
    const timer = window.setInterval(() => {
      setSeconds((value) => {
        if (value <= 1) {
          setRunning(false);
          setFocusFullMode(false);
          setCompletedSessions((count) => count + 1);
          setTrackedMinutes((minutes) => minutes + sessionLength);
          return 0;
        }
        return value - 1;
      });
    }, 1000);
    return () => window.clearInterval(timer);
  }, [running, sessionLength]);

  useEffect(() => {
    if (!running || screen !== "focus" || focusTab !== "timer" || focusFullMode) return;
    const idleTimer = window.setTimeout(() => setFocusFullMode(true), 10_000);
    return () => window.clearTimeout(idleTimer);
  }, [running, screen, focusTab, focusFullMode, lastFocusInteraction]);

  useEffect(() => {
    const onHash = () => {
      const night = hashWantsNight();
      setScreen(screenFromHash());
      setRunning(false);
      setFocusFullMode(false);
      setWeatherNight(night);
      if (hashWantsStorm()) {
        setWeatherDayIndex(2);
      } else if (hashWantsRain()) {
        setWeatherDayIndex(0);
      } else {
        setWeatherDayIndex(mondayFirstIndex(new Date().getDay()));
      }
      if (hashWantsEmptyCity()) {
        setWeatherPlace("");
      }
    };
    window.addEventListener("hashchange", onHash);
    return () => window.removeEventListener("hashchange", onHash);
  }, []);

  const open = (next: string) => {
    setNoEnter(false);
    setScreen(next);
    setRunning(false);
    setFocusFullMode(false);
    setDeskKeyboardOpen(false);
  };

  const weatherLive = wifiConnected && weatherPlace.length > 0;

  const goHome = () => {
    setNoEnter(false);
    setScreen("home");
    setRunning(false);
    setFocusFullMode(false);
    setDeskKeyboardOpen(false);
  };

  const registerFocusInteraction = () => {
    setFocusFullMode(false);
    setLastFocusInteraction(Date.now());
  };

  const setFocusLength = (minutes: number) => {
    setSessionLength(minutes);
    setSeconds(minutes * 60);
    setRunning(false);
  };

  const handleScroll = () => {
    const el = carousel.current;
    if (el) {
      const pagePosition = Math.max(0, el.scrollLeft / el.clientWidth);
      const progress = Math.min(1, pagePosition);
      el.style.setProperty("--swipe", String(progress));
      el.style.setProperty("--first-opacity", String(1 - progress * 0.38));
      el.style.setProperty("--second-opacity", String(0.62 + progress * 0.38));
      el.style.setProperty("--first-depth", `${progress * -55}px`);
      el.style.setProperty("--second-depth", `${(1 - progress) * -55}px`);
      el.style.setProperty("--first-angle", `${progress * -2.5}deg`);
      el.style.setProperty("--second-angle", `${(1 - progress) * 2.5}deg`);
      setPage(Math.round(pagePosition));
    }
  };

  const startDrag = (event: React.PointerEvent<HTMLDivElement>) => {
    if (editMode) return;
    const el = carousel.current;
    if (!el) return;
    dragStart.current = { x: event.clientX, scrollLeft: el.scrollLeft };
    didDrag.current = false;
  };

  const moveDrag = (event: React.PointerEvent<HTMLDivElement>) => {
    if (editMode) return;
    const el = carousel.current;
    if (!el || !dragStart.current) return;
    const distance = event.clientX - dragStart.current.x;
    if (Math.abs(distance) <= 5) return;
    if (appPressTimer.current) window.clearTimeout(appPressTimer.current);
    appPressTimer.current = null;
    appPressOrigin.current = null;
    if (!didDrag.current) {
      didDrag.current = true;
      el.setPointerCapture(event.pointerId);
      el.classList.add("is-dragging");
    }
    el.scrollLeft = dragStart.current.scrollLeft - distance;
  };

  const endDrag = (event: React.PointerEvent<HTMLDivElement>) => {
    const el = carousel.current;
    if (!el || !dragStart.current) return;
    dragStart.current = null;
    if (!didDrag.current) return;
    if (el.hasPointerCapture(event.pointerId)) el.releasePointerCapture(event.pointerId);
    el.classList.remove("is-dragging");
    const targetPage = Math.round(el.scrollLeft / el.clientWidth);
    el.scrollTo({ left: targetPage * el.clientWidth, behavior: "smooth" });
    if (didDrag.current) suppressClickUntil.current = performance.now() + 120;
    didDrag.current = false;
  };

  const blockDraggedClick = (event: React.MouseEvent<HTMLDivElement>) => {
    if (performance.now() > suppressClickUntil.current) return;
    event.preventDefault();
    event.stopPropagation();
  };

  const startAppPress = (event: React.PointerEvent<HTMLDivElement>, appId: string) => {
    if (appId === "add") return;
    const target = event.currentTarget;
    const pointerId = event.pointerId;
    const panelRect = target.closest(".panel")?.getBoundingClientRect();
    const initialPoint = {
      x: event.clientX - (panelRect?.left ?? 0),
      y: event.clientY - (panelRect?.top ?? 0),
    };
    appPressOrigin.current = { x: event.clientX, y: event.clientY };
    if (editMode) {
      setDraggingAppId(appId);
      setDragPoint(initialPoint);
      target.setPointerCapture(pointerId);
      return;
    }
    if (appPressTimer.current) window.clearTimeout(appPressTimer.current);
    appPressTimer.current = window.setTimeout(() => {
      setEditMode(true);
      setDraggingAppId(appId);
      setDragPoint(initialPoint);
      if (target.isConnected) target.setPointerCapture(pointerId);
    }, 500);
  };

  const moveApp = (event: React.PointerEvent<HTMLDivElement>) => {
    if (!draggingAppId) {
      if (
        appPressOrigin.current &&
        Math.hypot(
          event.clientX - appPressOrigin.current.x,
          event.clientY - appPressOrigin.current.y,
        ) > 7
      ) {
        if (appPressTimer.current) window.clearTimeout(appPressTimer.current);
        appPressTimer.current = null;
      }
      return;
    }
    const panelRect = event.currentTarget.closest(".panel")?.getBoundingClientRect();
    setDragPoint({
      x: event.clientX - (panelRect?.left ?? 0),
      y: event.clientY - (panelRect?.top ?? 0),
    });
    const el = carousel.current;
    if (el && panelRect && performance.now() - lastDragPageChange.current > 650) {
      const pageCount = Math.ceil(launcherOrder.length / 6);
      let nextPage = page;
      if (event.clientX > panelRect.right - 28) nextPage = Math.min(pageCount - 1, page + 1);
      if (event.clientX < panelRect.left + 28) nextPage = Math.max(0, page - 1);
      if (nextPage !== page) {
        lastDragPageChange.current = performance.now();
        el.scrollTo({ left: nextPage * el.clientWidth, behavior: "smooth" });
        return;
      }
    }
    const cells = Array.from(document.querySelectorAll<HTMLElement>("[data-launcher-id]")).filter(
      (element) => {
        const rect = element.getBoundingClientRect();
        return (
          !panelRect ||
          (rect.right > panelRect.left &&
            rect.left < panelRect.right &&
            rect.bottom > panelRect.top &&
            rect.top < panelRect.bottom)
        );
      },
    );
    const nearest = cells.reduce<{ element: HTMLElement; distance: number } | null>(
      (nearest, element) => {
        const rect = element.getBoundingClientRect();
        const distance = Math.hypot(
          event.clientX - (rect.left + rect.width / 2),
          event.clientY - (rect.top + rect.height / 2),
        );
        return !nearest || distance < nearest.distance ? { element, distance } : nearest;
      },
      null,
    );
    const targetId = nearest?.element.dataset.launcherId;
    if (!targetId || targetId === draggingAppId) return;
    const currentCell = cells.find((element) => element.dataset.launcherId === draggingAppId);
    if (currentCell && nearest) {
      const rect = currentCell.getBoundingClientRect();
      const currentDistance = Math.hypot(
        event.clientX - (rect.left + rect.width / 2),
        event.clientY - (rect.top + rect.height / 2),
      );
      if (nearest.distance + 16 >= currentDistance) return;
    }
    if (performance.now() - lastAppReorder.current < 180) return;
    lastAppReorder.current = performance.now();
    const previousPositions = new Map(
      Array.from(document.querySelectorAll<HTMLElement>("[data-launcher-id]")).map((element) => [
        element.dataset.launcherId,
        element.getBoundingClientRect(),
      ]),
    );
    flushSync(() => {
      setLauncherOrder((order) => {
        const next = [...order];
        const fromIndex = next.indexOf(draggingAppId);
        const toIndex = next.indexOf(targetId);
        if (fromIndex < 0 || toIndex < 0) return order;
        next.splice(fromIndex, 1);
        const insertionIndex = targetId === "add" ? Math.max(0, next.indexOf("add")) : toIndex;
        next.splice(insertionIndex, 0, draggingAppId);
        return next;
      });
    });
    requestAnimationFrame(() => {
      document.querySelectorAll<HTMLElement>("[data-launcher-id]").forEach((element) => {
        const id = element.dataset.launcherId;
        if (!id || id === draggingAppId) return;
        const previous = previousPositions.get(id);
        if (!previous) return;
        const current = element.getBoundingClientRect();
        const x = previous.left - current.left;
        const y = previous.top - current.top;
        if (!x && !y) return;
        element.animate(
          [{ transform: `translate(${x}px, ${y}px)` }, { transform: "translate(0, 0)" }],
          { duration: 210, easing: "cubic-bezier(.2,.8,.2,1)" },
        );
      });
    });
  };

  const finishAppPress = (event: React.PointerEvent<HTMLDivElement>) => {
    if (appPressTimer.current) window.clearTimeout(appPressTimer.current);
    appPressTimer.current = null;
    appPressOrigin.current = null;
    if (event.currentTarget.hasPointerCapture(event.pointerId)) {
      event.currentTarget.releasePointerCapture(event.pointerId);
    }
    setDraggingAppId(null);
    setDragPoint(null);
  };

  const todayIndex = (now.getDay() + 6) % 7;
  const weekData = [
    { day: "M", minutes: 60 },
    { day: "T", minutes: 95 },
    { day: "W", minutes: 130 },
    { day: "T", minutes: 80 },
    { day: "F", minutes: 110 },
    { day: "S", minutes: 35 },
    { day: "S", minutes: 0 },
  ].map((item, index) => (index === todayIndex ? { ...item, minutes: trackedMinutes } : item));
  const weeklyMinutes = weekData.reduce((total, item) => total + item.minutes, 0);
  const optionalLauncherItems = addedButtons.map((instance, index, instances) => {
    const item = supportedButtons.find(({ id }) => id === instance.type)!;
    const typeCount = instances.filter(({ type }) => type === instance.type).length;
    const instanceNumber = instances
      .slice(0, index + 1)
      .filter(({ type }) => type === instance.type).length;
    return {
      ...item,
      id: `${item.id}-${instance.instanceId}`,
      label: instance.label || (typeCount > 1 ? `${item.label} ${instanceNumber}` : item.label),
      className: "gray",
      removable: true,
      instanceId: instance.instanceId,
      status: instance.active,
      onClick: () => {
        if (item.id === "light" || item.id === "fan") {
          setAddedButtons((buttons) =>
            buttons.map((button) =>
              button.instanceId === instance.instanceId
                ? { ...button, active: !button.active }
                : button,
            ),
          );
        }
        if (item.id === "camera") {
          setViewCameraName(instance.label || item.label);
          open("camera-view");
        }
        if (item.id === "ac") open("room");
        if (item.id === "weather") open("weather");
        if (item.id === "radio") open("music");
        if (item.id === "scenes") {
          setLights(true);
          setBrightness(35);
        }
      },
    };
  });
  const launcherItems = [
    {
      id: "focus",
      label: "Focus",
      icon: "focus" as IconName,
      className: "lime",
      removable: false,
      onClick: () => open("focus"),
    },
    {
      id: "weather",
      label: "Weather",
      icon: "sun" as IconName,
      className: "gray",
      removable: false,
      onClick: () => open("weather"),
    },
    /* Music tile temporarily removed from Home. */
    {
      id: "settings",
      label: "Settings",
      icon: "settings" as IconName,
      className: "gray",
      removable: false,
      onClick: () => open("settings"),
    },
    ...optionalLauncherItems,
    {
      id: "camera",
      label: "Camera",
      icon: "camera" as IconName,
      className: "gray",
      removable: false,
      onClick: () => {
        if (cameraConfigured) {
          setViewCameraName(cameraName.trim() || "Camera");
          open("camera-view");
        } else {
          open("camera-setup");
        }
      },
    },
  ];
  const orderedLauncherItems = [...launcherItems].filter(({ id }) => id !== "weather" && id !== "focus").sort(
    (a, b) => launcherOrder.indexOf(a.id) - launcherOrder.indexOf(b.id),
  );
  const launcherPages = Array.from(
    { length: Math.ceil(orderedLauncherItems.length / 3) },
    (_, index) => orderedLauncherItems.slice(index * 3, index * 3 + 3),
  );
  const draggingLauncherItem = orderedLauncherItems.find(({ id }) => id === draggingAppId);

  backRef.current = null;
  const titleBar = (title: string, eyebrow: string, onBack = goHome) => {
    backRef.current = onBack;
    return (
      <div className="title-bar">
        <div className="title-spacer" />
        <div>
          <span>{eyebrow}</span>
          <h1>{title}</h1>
        </div>
        <div className="title-spacer" />
      </div>
    );
  };

  const SWIPE_EDGE = 30;
  const SWIPE_COMMIT = 150;
  const onSwipeDown = (e: React.PointerEvent<HTMLElement>) => {
    if (screen === "home" || focusFullMode || !backRef.current || swipeSettling) return;
    const left = e.currentTarget.getBoundingClientRect().left;
    if (e.clientX - left > SWIPE_EDGE) return;
    swipe.current = { id: e.pointerId, x0: e.clientX, dx: 0 };
    e.currentTarget.setPointerCapture(e.pointerId);
    e.stopPropagation();
  };
  const onSwipeMove = (e: React.PointerEvent<HTMLElement>) => {
    const s = swipe.current;
    if (!s || s.id !== e.pointerId) return;
    s.dx = Math.max(0, Math.min(480, e.clientX - s.x0));
    setSwipeDx(s.dx);
  };
  const onSwipeUp = (e: React.PointerEvent<HTMLElement>) => {
    const s = swipe.current;
    if (!s || s.id !== e.pointerId) return;
    swipe.current = null;
    if (s.dx > 4) suppressClickUntil.current = Date.now() + 300;
    const back = backRef.current;
    setSwipeSettling(true);
    if (s.dx >= SWIPE_COMMIT && back) {
      setSwipeDx(480);
      window.setTimeout(() => {
        flushSync(() => {
          back();
          setNoEnter(true);
          setSwipeSettling(false);
          setSwipeDx(0);
        });
      }, 180);
    } else {
      setSwipeDx(0);
      window.setTimeout(() => setSwipeSettling(false), 200);
    }
  };

  const homeDownX = useRef<number | null>(null);
  const onHomeDown = (e: React.PointerEvent) => { homeDownX.current = e.clientX; };
  const onHomeUp = (e: React.PointerEvent) => {
    const x0 = homeDownX.current; homeDownX.current = null;
    if (x0 != null && e.clientX - x0 < -60) { setCrewIdx(0); open("crew"); } // swipe right-to-left -> Crew
  };
  const crewDownX = useRef<number | null>(null);
  const onCrewDown = (e: React.PointerEvent) => { crewDownX.current = e.clientX; };
  const onCrewUp = (e: React.PointerEvent) => {
    const x0 = crewDownX.current; crewDownX.current = null;
    if (x0 == null) return;
    const dx = e.clientX - x0;
    if (dx < -45) setCrewIdx((n) => Math.min(CREW_MENU.length - 1, n + 1)); // swipe left -> next poster
    else if (dx > 45) { if (crewIdx === 0) goHome(); else setCrewIdx((n) => Math.max(0, n - 1)); } // swipe right -> prev / home
  };

  const renderScreens = (screen: string) => (
    <>
        {screen === "home" && (
          <div className="screen chart-home home-screen" onPointerDown={onHomeDown} onPointerUp={onHomeUp}>
            <header className="chart-heading">
              <div className="chart-brand">
                <svg className="straw-mark" viewBox="0 0 64 64" fill="none" aria-hidden="true">
                  <path d="M12 48L52 16M12 16L52 48" stroke="#1A566F" strokeWidth="6" strokeLinecap="round" />
                  <circle cx="32" cy="34" r="17" fill="#FFF7DF" stroke="#1A566F" strokeWidth="3" />
                  <path d="M17 25C19 13 24 8 32 8S45 13 47 25" fill="#F5CC6D" stroke="#1A566F" strokeWidth="3" />
                  <path d="M16 24C23 27 41 27 48 24" stroke="#D65744" strokeWidth="5" />
                  <path d="M10 27C20 31 44 31 54 27" stroke="#F5CC6D" strokeWidth="6" strokeLinecap="round" />
                  <circle cx="26" cy="35" r="2.7" fill="#1A566F" /><circle cx="38" cy="35" r="2.7" fill="#1A566F" />
                  <path d="M28 44H36M32 41V47" stroke="#1A566F" strokeWidth="2" strokeLinecap="round" />
                </svg>
                <span><small>DESKDECK</small><strong>Set sail!</strong></span>
              </div>
              <small>GRAND LINE / 01</small>
            </header>
            <div className="chart-map">
              <div className="voyage-scene home-scene">
                <div className="voyage-sky" aria-hidden="true" />
                <img className="voyage-ship-cutout" src="/grand-voyage-straw-flag.png" alt="All ten Straw Hat crew sailing under their pirate flag" />
                <div className="log-copy">
                  <small>SHIP&apos;S LOG · AT ANCHOR</small>
                  <strong>{new Date().toLocaleTimeString([], { hour: "2-digit", minute: "2-digit", hour12: false })}</strong>
                  <em>{new Date().toLocaleDateString([], { weekday: "short", month: "short", day: "numeric" })}</em>
                </div>
                <div className="wx-badge"><SunMini /><b>28°</b><small>Ho Chi Minh</small></div>
              </div>
            </div>
          </div>
        )}

        {screen === "crew" && ((): React.ReactNode => {
          backRef.current = goHome;
          return (
          <div className="screen chart-home crew-screen" onPointerDown={onCrewDown} onPointerUp={onCrewUp}>
            <header className="chart-heading">
              <div className="chart-brand">
                <svg className="straw-mark" viewBox="0 0 64 64" fill="none" aria-hidden="true">
                  <path d="M12 48L52 16M12 16L52 48" stroke="#1A566F" strokeWidth="6" strokeLinecap="round" />
                  <circle cx="32" cy="34" r="17" fill="#FFF7DF" stroke="#1A566F" strokeWidth="3" />
                  <path d="M17 25C19 13 24 8 32 8S45 13 47 25" fill="#F5CC6D" stroke="#1A566F" strokeWidth="3" />
                  <path d="M16 24C23 27 41 27 48 24" stroke="#D65744" strokeWidth="5" />
                  <path d="M10 27C20 31 44 31 54 27" stroke="#F5CC6D" strokeWidth="6" strokeLinecap="round" />
                  <circle cx="26" cy="35" r="2.7" fill="#1A566F" /><circle cx="38" cy="35" r="2.7" fill="#1A566F" />
                  <path d="M28 44H36M32 41V47" stroke="#1A566F" strokeWidth="2" strokeLinecap="round" />
                </svg>
                <span><small>DESKDECK</small><strong>Crew</strong></span>
              </div>
              <small>GRAND LINE / 01</small>
            </header>
            <div className="chart-map">
              <div className="carousel">
                {CREW_MENU.map((c, i) => {
                  const off = i - crewIdx;
                  if (Math.abs(off) > 2) return null;
                  const a = Math.abs(off);
                  const tx = off * 152;
                  const sc = off === 0 ? 1 : 0.78;
                  const op = a === 0 ? 1 : a === 1 ? 0.5 : 0;
                  return (
                    <button
                      key={c.app}
                      className={off === 0 ? "cslide center" : "cslide side"}
                      data-crew={c.role}
                      style={{ transform: `translateX(${tx}px) scale(${sc})`, opacity: op, zIndex: 10 - a } as React.CSSProperties}
                      onClick={() => (off === 0 ? open(c.app) : setCrewIdx(i))}
                    >
                      <span className="pin" aria-hidden="true" />
                      <span className="wanted">WANTED</span>
                      <span className="photo" aria-hidden="true" />
                      <span className="doa">DEAD OR ALIVE</span>
                      <b className="pname">{c.name}</b>
                      <span className="bounty"><i>&#3647;</i>{c.bounty},000,000</span>
                      <span className="marine">MARINE</span>
                    </button>
                  );
                })}
              </div>
            </div>
          </div>
          );
        })()}
        {screen === "weather" && (
          <div
            className="screen detail-screen weather-screen"
            data-kind={weatherScreenKind(
              weatherLive,
              weatherPlace,
              weatherWeek[weatherDayIndex].code,
            )}
            data-night={weatherNight ? "1" : "0"}
          >
            {(backRef.current = goHome) && null}
            <div className="title-bar weather-chrome">
              <div className="title-spacer" />
              <div className="wx-title">
                <span>Lookout</span>
                <button
                  className="ribbon-button"
                  onClick={() => {
                    setWeatherQuery("");
                    setWeatherHits([]);
                    setDeskKeyboardOpen(false);
                    open("weather-settings");
                  }}
                  aria-label="Weather settings"
                >
                  <h1>Weather<Helm /></h1>
                </button>
              </div>
              <div className="title-spacer" />
            </div>
            <WeatherForecastView
              live={weatherLive}
              place={weatherPlace}
              dayIndex={weatherDayIndex}
              onDayIndex={setWeatherDayIndex}
              night={weatherNight}
            />
          </div>
        )}

        {screen === "idle-weather" && (
          <div
            className="screen detail-screen weather-screen weather-idle"
            data-kind={weatherScreenKind(
              weatherLive,
              weatherPlace,
              weatherWeek[weatherDayIndex].code,
            )}
            data-night={weatherNight ? "1" : "0"}
          >
            <WeatherForecastView
              live={weatherLive}
              place={weatherPlace}
              dayIndex={weatherDayIndex}
              onDayIndex={setWeatherDayIndex}
              night={weatherNight}
            />
          </div>
        )}

        {screen === "weather-settings" && (
          <div className={`screen detail-screen city-screen${deskKeyboardOpen ? " city-typing" : ""}`}>
            <div className="city-sky" aria-hidden="true">
              <i className="wx-sun" />
              <i className="wx-cloud c1" />
              <i className="wx-cloud c2" />
              <svg className="city-sea" viewBox="0 0 480 90" preserveAspectRatio="none">
                <path d="M0 26 Q 30 12 60 26 T 120 26 T 180 26 T 240 26 T 300 26 T 360 26 T 420 26 T 480 26 V 90 H 0 Z" fill="#2a8fc0" stroke="#142536" strokeWidth="3" />
                <path d="M0 50 Q 40 36 80 50 T 160 50 T 240 50 T 320 50 T 400 50 T 480 50 V 90 H 0 Z" fill="#1c6f9b" stroke="#142536" strokeWidth="3" />
              </svg>
            </div>
            {titleBar("Next island", "Lookout", () => {
              setDeskKeyboardOpen(false);
              open("weather");
            })}
            <div className="city-port">
              <svg viewBox="0 0 24 24" aria-hidden="true">
                <circle cx="12" cy="5" r="2.4" />
                <path d="M12 7.4 V20 M7 11 H17 M4.5 14.5 C5 18.5 8 20.5 12 20.5 S19 18.5 19.5 14.5" />
              </svg>
              <span>
                <small>Anchored at</small>
                <b>{weatherPlace || "No island yet"}</b>
              </span>
            </div>
            <div className="city-search">
              <label htmlFor="weather-city">Chart a course to</label>
              <div className="city-search-row">
                <div className="city-field">
                  <svg viewBox="0 0 24 24" aria-hidden="true">
                    <path d="M3.5 16.5 L13 7" />
                    <path d="M12 6 L15 3 L21 9 L18 12 Z" />
                  </svg>
                  <input
                    id="weather-city"
                    value={weatherQuery}
                    placeholder="Island or city name"
                    onChange={(event) => {
                      setWeatherQuery(event.target.value);
                      setWeatherHits([]);
                    }}
                    onFocus={() => setDeskKeyboardOpen(true)}
                    onPointerDown={() => setDeskKeyboardOpen(true)}
                  />
                </div>
                <button
                  className="city-go"
                  type="button"
                  disabled={!weatherQuery.trim()}
                  onClick={() => {
                    setDeskKeyboardOpen(false);
                    const q = weatherQuery.trim().toLowerCase();
                    setWeatherHits(
                      weatherGeoHits.filter((hit) => hit.name.toLowerCase().includes(q)),
                    );
                  }}
                >
                  Spy
                </button>
              </div>
            </div>
            <div className="sub-settings city-results">
              <span className="city-label">Islands sighted</span>
              <div className="city-list" aria-label="City matches">
                {weatherHits.length === 0 ? (
                  <div className="city-empty">
                    <svg viewBox="0 0 60 60" aria-hidden="true">
                      <circle cx="30" cy="30" r="22" className="ce-ring" />
                      <path d="M30 6 L35 30 L30 54 L25 30 Z" className="ce-ns" />
                      <path d="M6 30 L30 25 L54 30 L30 35 Z" className="ce-ew" />
                      <circle cx="30" cy="30" r="4" className="ce-hub" />
                    </svg>
                    <small>{weatherQuery.trim() ? "No land by that name on the chart. Try another spelling." : "Name an island or city, then tap Spy."}</small>
                  </div>
                ) : (
                  weatherHits.map((hit) => (
                    <button
                      className={`city-hit${hit.name === weatherPlace ? " is-current" : ""}`}
                      key={hit.name}
                      type="button"
                      onClick={() => {
                        setWeatherPlace(hit.name);
                        setDeskKeyboardOpen(false);
                        open("weather");
                      }}
                    >
                      <svg className="city-pin" viewBox="0 0 24 24" aria-hidden="true">
                        <path d="M12 22 C 7 15 5 12 5 9 A 7 7 0 0 1 19 9 C 19 12 17 15 12 22 Z" />
                        <circle cx="12" cy="9" r="2.6" />
                      </svg>
                      <span>
                        <b>{hit.name}</b>
                        <small>{hit.meta}</small>
                      </span>
                      <Icon name="chevron" size={18} />
                    </button>
                  ))
                )}
              </div>
            </div>
            {deskKeyboardOpen && <DeskKeyboard onClose={() => setDeskKeyboardOpen(false)} />}
          </div>
        )}

        {screen === "camera-setup" && (
          <div className="screen detail-screen camera-setup-screen">
            {titleBar("Add camera", "Spyglass setup")}
            <button className="camera-help-btn" aria-label="How to connect" onClick={() => setCameraHelp(true)}>?</button>
            <div className="sub-settings camera-setup-fields">
              <div className="wifi-form"><label>Camera name</label><input value={cameraName} onChange={(event) => setCameraName(event.target.value)} onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>IP or hostname</label><input defaultValue="10.10.30.104" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>Port</label><input defaultValue="8081" inputMode="numeric" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>MJPEG path</label><input defaultValue="/" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>Username (optional)</label><input placeholder="Username" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>Password (optional)</label><input placeholder="••••••••" type="password" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
            </div>
            <div className="camera-setup-footer">
              {cameraTestStatus && <small className="camera-test-feedback">{cameraTestStatus}</small>}
              <div className="camera-setup-actions">
                <button className="secondary-setting-button" onClick={() => setCameraTestStatus("Connection test is available on the DeskDECK device")}>Test connection</button>
                <button className="primary-setting-button" onClick={() => {
                  if (!cameraName.trim()) return;
                  setCameraConfigured(true);
                  setViewCameraName(cameraName.trim());
                  goHome();
                }}>Save camera</button>
              </div>
            </div>
            {deskKeyboardOpen && <DeskKeyboard onClose={() => setDeskKeyboardOpen(false)} />}
            {cameraHelp && (
              <div className="camera-help-modal" onClick={() => setCameraHelp(false)}>
                <div className="camera-help-card" onClick={(event) => event.stopPropagation()}>
                  <h3>How to connect</h3>
                  <div className="camera-help-body">
                    <p>Enter a camera that streams MJPEG over HTTP (multipart/x-mixed-replace). RTSP and H.264 are not supported.</p>
                    <ul>
                      <li><b>IP or hostname</b> — camera IP, e.g. 192.168.1.18</li>
                      <li><b>Port</b> — stream port, e.g. 8090</li>
                      <li><b>MJPEG path</b> — stream path, e.g. /stream.mjpeg or /?action=stream</li>
                      <li><b>Username / Password</b> — only if the camera needs a login</li>
                    </ul>
                    <p className="camera-help-tip">Tip: a smaller, lower-fps stream is smoother, e.g. ?w=320&amp;fps=10</p>
                  </div>
                  <button className="primary-setting-button" onClick={() => setCameraHelp(false)}>Got it</button>
                </div>
              </div>
            )}
          </div>
        )}

        {screen === "camera-view" && (
          <div className="screen detail-screen">
            {titleBar(viewCameraName, "Spyglass", goHome)}
            <div className="camera-preview camera-preview-cover" aria-label="Live camera preview shown with centered cover crop">
              <div className="camera-scene" aria-hidden="true">
                <div className="camera-scene-window" />
                <div className="camera-scene-desk" />
                <div className="camera-scene-plant" />
              </div>
              <small className="camera-live-badge"><i /> LIVE · 320×240</small>
            </div>
            <div className="camera-ptz" aria-label="Pan and tilt controls">
              <button className="camera-ptz-btn up" aria-label="Pan up"><i /></button>
              <button className="camera-ptz-btn left" aria-label="Pan left"><i /></button>
              <span className="camera-ptz-hub" aria-hidden="true" />
              <button className="camera-ptz-btn right" aria-label="Pan right"><i /></button>
              <button className="camera-ptz-btn down" aria-label="Pan down"><i /></button>
            </div>
          </div>
        )}

        {screen === "focus" && (
          <div
            className="screen detail-screen focus-screen"
            onPointerDown={registerFocusInteraction}
          >
            {(backRef.current = goHome) && null}
            <div className="title-bar">
              <div className="title-spacer" />
              <div>
                <span>Captain's watch</span>
                <button className="ribbon-button" onClick={() => open("focus-settings")} aria-label="Focus settings">
                  <h1>Focus<Helm /></h1>
                </button>
              </div>
              <div className="title-spacer" />
            </div>

            <nav className="focus-tabs" aria-label="Focus views">
              {(["timer", "today", "week"] as const).map((tab) => (
                <button
                  className={focusTab === tab ? "active" : ""}
                  key={tab}
                  onClick={() => {
                    if (focusTab === "timer" && tab !== "timer") setRunning(false);
                    setFocusTab(tab);
                  }}
                >
                  {tab === "timer" ? "Voyage" : tab === "today" ? "Logbook" : "Chart"}
                </button>
              ))}
            </nav>

            {focusTab === "timer" && (() => {
              const total = sessionLength * 60;
              const sailed = Math.min(1, Math.max(0, 1 - seconds / total));
              const angle = sailed * 2 * Math.PI - Math.PI / 2;
              const shipX = 107 + Math.cos(angle) * 92;
              const shipY = 107 + Math.sin(angle) * 92;
              const leg = completedSessions % 4;
              const status = running
                ? "Under way"
                : seconds === 0
                  ? "Landfall!"
                  : seconds < total
                    ? "At anchor"
                    : "Ready to sail";
              return (
                <div className="focus-view timer-view voyage-timer">
                  <div className="voyage-dial" style={{ "--sailed": `${sailed * 360}deg` } as React.CSSProperties}>
                    <svg className="voyage-route" viewBox="0 0 214 214" aria-hidden="true">
                      <circle cx="107" cy="107" r="92" className="route-sea" />
                      <circle cx="107" cy="107" r="92" className="route-ahead" />
                      <circle
                        cx="107"
                        cy="107"
                        r="92"
                        className="route-wake"
                        pathLength={360}
                        strokeDasharray={`${sailed * 360} 360`}
                        transform="rotate(-90 107 107)"
                      />
                      {["N", "E", "S", "W"].map((dir, i) => (
                        <text key={dir} x={107 + Math.cos((i * Math.PI) / 2 - Math.PI / 2) * 74} y={111 + Math.sin((i * Math.PI) / 2 - Math.PI / 2) * 74} className="route-dir">{dir}</text>
                      ))}
                      <g className="route-port" transform="translate(107 15)">
                        <circle r="7" /><path d="M-3 2h6M0 -4v6" />
                      </g>
                    </svg>
                    <div className="voyage-face">
                      <span>{status}</span>
                      <strong>
                        {pad(Math.floor(seconds / 60))}
                        <em>:</em>
                        {pad(seconds % 60)}
                      </strong>
                      <small>Leg {leg + 1} of 4</small>
                    </div>
                    <svg
                      className="voyage-ship"
                      viewBox="0 0 40 40"
                      style={{ left: shipX - 17, top: shipY - 20 }}
                      aria-hidden="true"
                    >
                      <path className="ship-sail" d="M21 6 L21 27 L9 27 Z" />
                      <path className="ship-jib" d="M23 10 L23 27 L31 27 Z" />
                      <path className="ship-mast" d="M22 4 V29" />
                      <path className="ship-flag" d="M22 4 L28 5.5 L22 7 Z" />
                      <path className="ship-hull" d="M5 29 H35 L31 35 H10 Z" />
                      <path className="ship-wave" d="M3 37 q3 -2 6 0 t6 0 t6 0 t6 0 t6 0 t6 0" />
                    </svg>
                  </div>
                  <div className="voyage-islands" aria-label={`Leg ${leg + 1} of 4, long break at harbour`}>
                    {[0, 1, 2, 3].map((i) => (
                      <i key={i} className={i < leg ? "reached" : i === leg ? "current" : ""} />
                    ))}
                    <b>Harbour</b>
                  </div>
                  <div className="focus-actions">
                    <button
                      className="start-button"
                      onClick={() => {
                        if (seconds === 0) setSeconds(total);
                        setRunning(!running);
                      }}
                    >
                      <VoyageGlyph
                        kind={running ? "anchor-down" : seconds === 0 ? "again" : seconds < total ? "anchor-up" : "sail"}
                      />
                      <span>
                        {running
                          ? "Drop anchor"
                          : seconds === 0
                            ? "Sail again"
                            : seconds < total
                              ? "Weigh anchor"
                              : "Set sail"}
                      </span>
                    </button>
                  </div>
                </div>
              );
            })()}

            {focusTab === "today" && (() => {
              const goalPart = Math.min(1, trackedMinutes / dailyGoal);
              const goalDone = trackedMinutes >= dailyGoal;
              const toGo = Math.max(0, dailyGoal - trackedMinutes);
              const coins = Math.round(goalPart * 9);
              const log = [
                ["11:40", index0Minutes(trackedMinutes)],
                ["10:05", 25],
                ["09:20", 25],
              ] as const;
              function index0Minutes(m: number) {
                return m < 45 ? m : 45;
              }
              return (
                <div className="focus-view logbook-view">
                  <section className="logbook-hero">
                    <div>
                      <span>Sailed today</span>
                      <strong>
                        {Math.floor(trackedMinutes / 60)}h<em>{pad(trackedMinutes % 60)}m</em>
                      </strong>
                      <small>
                        {completedSessions} legs - {goalDone ? "treasure found" : `${toGo} min to treasure`}
                      </small>
                    </div>
                    <div className={`logbook-chest ${goalDone ? "is-open" : ""}`}>
                      <svg viewBox="0 0 96 80" aria-hidden="true">
                        <ellipse className="chest-shadow" cx="48" cy="75" rx="40" ry="4" />
                        <rect className="chest-box" x="10" y="38" width="76" height="34" rx="5" />
                        <g className="chest-coins">
                          {Array.from({ length: coins }, (_, i) => (
                            <ellipse key={i} cx={22 + (i % 5) * 13 + (i >= 5 ? 6 : 0)} cy={i >= 5 ? 31 : 37} rx="6.5" ry="3.6" />
                          ))}
                        </g>
                        <path className="chest-band" d="M29 38 V72 M67 38 V72" />
                        <g className="chest-lid-group">
                          <path className="chest-lid" d="M10 38 V28 Q48 8 86 28 V38 Z" />
                          <path className="chest-band" d="M29 19 V38 M67 19 V38" />
                        </g>
                        <rect className="chest-lock" x="42" y="34" width="12" height="13" rx="2" />
                      </svg>
                      <b>{Math.round(goalPart * 100)}%</b>
                    </div>
                  </section>

                  <section className="logbook-course" aria-label="Today's course">
                    <span className="course-port">Port</span>
                    <div className="course-route">
                      {Array.from({ length: 8 }, (_, i) => (
                        <i key={i} className={i < completedSessions ? "reached" : ""}>
                          {i < completedSessions && <b>{i + 1}</b>}
                        </i>
                      ))}
                    </div>
                    <span className="course-goal" aria-label="Daily goal">
                      <svg viewBox="0 0 24 20" aria-hidden="true"><path d="M3 9 Q12 1 21 9 V18 H3 Z" /><path d="M3 9 H21 M9 5 V18 M15 5 V18" /><rect x="10.5" y="8" width="3" height="4" rx=".6" /></svg>
                    </span>
                  </section>

                  <section className="logbook-plaques">
                    <div>
                      <span>Days at sea</span>
                      <strong>4</strong>
                      <small>best 9</small>
                    </div>
                    <div>
                      <span>Longest voyage</span>
                      <strong>45</strong>
                      <small>min - at 10:05</small>
                    </div>
                  </section>

                  <section className="logbook-page">
                    <header>
                      <span>Ship's log</span>
                      <b>Goal {dailyGoal} min</b>
                    </header>
                    {log.map(([time, minutes], index) => (
                      <div className="logbook-entry" key={time}>
                        <time>{time}</time>
                        <i aria-hidden="true">
                          <svg viewBox="0 0 24 24"><path d="M12 3v12M12 4 5 14h7M13 6l5 8h-5M4 16h16l-3 4H7Z" /></svg>
                        </i>
                        <span>Sailed {minutes} min</span>
                        <strong>Leg {completedSessions - index}</strong>
                      </div>
                    ))}
                  </section>
                </div>
              );
            })()}

            {focusTab === "week" && (() => {
              const hm = (m: number) => `${Math.floor(m / 60)}h ${pad(Math.round(m) % 60)}m`;
              const sailedDays = weekData.map((d, i) => (i > todayIndex ? { ...d, minutes: 0 } : d));
              const weekSailed = sailedDays.reduce((t, d) => t + d.minutes, 0);
              const maxMin = Math.max(...sailedDays.map((d) => d.minutes), 1);
              const weekGoal = 600;
              const goalPart = Math.min(1, weekSailed / weekGoal);
              const best = sailedDays.reduce((top, d, i) => (d.minutes > sailedDays[top].minutes ? i : top), 0);
              const dayNames = ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"];
              return (
                <div className="focus-view chart-view">
                  <section className="chart-week-hero">
                    <div>
                      <span>This week</span>
                      <strong>
                        {Math.floor(weekSailed / 60)}<em>h</em> {pad(weekSailed % 60)}<em>m</em>
                      </strong>
                      <small>
                        {Math.round(weekSailed / sessionLength)} legs at sea
                      </small>
                    </div>
                    <b className="chart-trend">+12% vs last week</b>
                  </section>

                  <section className="chart-sea" aria-label="Minutes sailed each day">
                    {sailedDays.map(({ day, minutes }, index) => (
                      <div
                        className={`chart-day ${index === todayIndex ? "today" : ""} ${index > todayIndex ? "ahead" : ""}`}
                        key={`${day}-${index}`}
                      >
                        <small>{index > todayIndex ? "" : minutes}</small>
                        <span>
                          <i style={{ height: index > todayIndex ? 0 : `${Math.max(4, (minutes / maxMin) * 100)}%` }} />
                        </span>
                        <b>{day}</b>
                      </div>
                    ))}
                  </section>

                  <section className="chart-goal">
                    <header>
                      <span>Weekly crossing</span>
                      <b>
                        {hm(weekSailed)} / {weekGoal / 60}h
                      </b>
                    </header>
                    <div className="chart-goal-route">
                      <i style={{ width: `${goalPart * 100}%` }} />
                      <svg className="chart-goal-ship" viewBox="0 0 40 40" style={{ left: `calc(${goalPart * 100}% - 14px)` }} aria-hidden="true">
                        <path className="ship-sail" d="M21 6 L21 27 L9 27 Z" />
                        <path className="ship-jib" d="M23 10 L23 27 L31 27 Z" />
                        <path className="ship-mast" d="M22 4 V29" />
                        <path className="ship-flag" d="M22 4 L28 5.5 L22 7 Z" />
                        <path className="ship-hull" d="M5 29 H35 L31 35 H10 Z" />
                      </svg>
                      <span className="course-goal" aria-label="Weekly goal">
                        <svg viewBox="0 0 24 20" aria-hidden="true"><path d="M3 9 Q12 1 21 9 V18 H3 Z" /><path d="M3 9 H21 M9 5 V18 M15 5 V18" /><rect x="10.5" y="8" width="3" height="4" rx=".6" /></svg>
                      </span>
                    </div>
                  </section>

                  <section className="logbook-plaques">
                    <div>
                      <span>Daily average</span>
                      <strong>{Math.round(weekSailed / (todayIndex + 1))}</strong>
                      <small>min a day</small>
                    </div>
                    <div>
                      <span>Best day</span>
                      <strong>{sailedDays[best].minutes}</strong>
                      <small>min - {dayNames[best]}</small>
                    </div>
                  </section>
                </div>
              );
            })()}

            {focusFullMode && (
              <button
                className="focus-full-mode"
                onClick={registerFocusInteraction}
                aria-label="Exit full focus mode"
              >
                {(() => {
                  const sailed = Math.min(1, Math.max(0, 1 - seconds / (sessionLength * 60)));
                  return (
                    <div className={`sunny-voyage ${focusSceneArt ? "has-scene-art" : ""}`}>
                      {/* Scene image slot: drop your own artwork at figma/public/focus-scene.png (480x480).
                          When it loads it replaces the drawn sky, sun, clouds, sea and ship; the time,
                          tag and progress bar stay on top. Without it the drawn scene is shown. */}
                      <img
                        className="focus-scene-art"
                        src="/focus-scene.png"
                        alt=""
                        onLoad={() => setFocusSceneArt(true)}
                        onError={() => setFocusSceneArt(false)}
                      />
                      <VoyageMap leg={completedSessions % 4} sailed={sailed} />
                      <div className="map-timer">
                        <div className="map-scroll">
                          {`${pad(Math.floor(seconds / 60))}:${pad(seconds % 60)}`.split("").map((ch, i) =>
                            ch === ":" ? (
                              <em key={i}>:</em>
                            ) : (
                              <b key={i} className={`ink-digit d${i}`}>{ch}</b>
                            ),
                          )}
                        </div>
                        <span className="map-tag">
                          Leg {(completedSessions % 4) + 1} of 4 - bound for {CHART_STOPS[(completedSessions % 4) + 1].name}
                        </span>
                      </div>
                    </div>
                  );
                })()}
              </button>
            )}
          </div>
        )}

        {screen === "focus-settings" && (
          <div className="screen detail-screen">
            {titleBar("Voyage plan", "Captain's watch", () => open("focus"))}
            <div className="sub-settings focus-settings-list voyage-plan">
              <section className="plan-route" aria-label="One focus cycle">
                <header>
                  <span>One cycle</span>
                  <b>
                    {Math.floor((sessionLength * 4 + 5 * 3 + 15) / 60)}h {pad((sessionLength * 4 + 5 * 3 + 15) % 60)}m
                  </b>
                </header>
                <div className="plan-strip">
                  {[0, 1, 2, 3].map((i) => (
                    <Fragment key={i}>
                      <i className="plan-sail" style={{ flexGrow: sessionLength }}>
                        <svg viewBox="0 0 40 40" aria-hidden="true">
                          <path className="ship-sail" d="M21 6 L21 27 L9 27 Z" />
                          <path className="ship-mast" d="M22 4 V29" />
                          <path className="ship-hull" d="M5 29 H35 L31 35 H10 Z" />
                        </svg>
                        <b>{sessionLength}</b>
                      </i>
                      {i < 3 ? (
                        <i className="plan-rest" style={{ flexGrow: 9 }}><b>5</b></i>
                      ) : (
                        <i className="plan-harbour" style={{ flexGrow: 15 }}><b>15</b></i>
                      )}
                    </Fragment>
                  ))}
                </div>
                <footer className="plan-legend">
                  <span><i className="plan-sail" />Focus</span>
                  <span><i className="plan-rest" />Short rest</span>
                  <span><i className="plan-harbour" />Long break</span>
                  <em>minutes</em>
                </footer>
              </section>

              <span className="section-label">Leg length</span>
              <div className="duration-options plan-legs">
                {([
                  [15, "Short hop"],
                  [25, "Steady"],
                  [45, "Long haul"],
                ] as const).map(([minutes, name]) => (
                  <button
                    className={sessionLength === minutes ? "selected" : ""}
                    key={minutes}
                    onClick={() => setFocusLength(minutes)}
                  >
                    <strong>{minutes}<em>min</em></strong>
                    <small>{name}</small>
                  </button>
                ))}
              </div>

              <span className="section-label">Daily treasure</span>
              <div className="goal-stepper plan-goal">
                <button onClick={() => setDailyGoal((goal) => Math.max(30, goal - 30))} aria-label="Less">
                  <Icon name="minus" />
                </button>
                <div>
                  <strong>{dailyGoal} min</strong>
                  <small>
                    {Math.floor(dailyGoal / 60)}h {pad(dailyGoal % 60)}m a day - about {Math.ceil(dailyGoal / sessionLength)} legs
                  </small>
                </div>
                <button onClick={() => setDailyGoal((goal) => Math.min(480, goal + 30))} aria-label="More">
                  <Icon name="plus" />
                </button>
              </div>

              <button className="toggle-setting" onClick={() => setAutoBreak(!autoBreak)}>
                <span className="setting-symbol">
                  <svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" aria-hidden="true">
                    <circle cx="12" cy="5" r="2" /><path d="M12 7v13M8 10h8M5 14c0 4 3 6 7 6s7-2 7-6" />
                  </svg>
                </span>
                <span>
                  <b>Drop anchor automatically</b>
                  <small>Start the rest right after each leg</small>
                </span>
                <i className={autoBreak ? "on" : ""}>
                  <u />
                </i>
              </button>
            </div>
          </div>
        )}

        {screen === "room" && (
          <div className="screen detail-screen">
            {titleBar("My room", "Quarters")}
            <div className="climate-card">
              <div>
                <span>Current climate</span>
                <strong>{temperature}°</strong>
                <small>Comfortable</small>
              </div>
              <div className="climate-icon">
                <Icon name="thermometer" size={35} />
              </div>
            </div>
            <div className="device-grid">
              <button
                className={`device-card ${lights ? "on warm" : ""}`}
                onClick={() => setLights(!lights)}
              >
                <div className="device-top">
                  <span>
                    <Icon name="bulb" size={27} />
                  </span>
                  <i />
                </div>
                <b>Desk light</b>
                <small>{lights ? `${brightness}% brightness` : "Off"}</small>
              </button>
              <button
                className={`device-card ${fan ? "on cool" : ""}`}
                onClick={() => setFan(!fan)}
              >
                <div className="device-top">
                  <span>
                    <Icon name="fan" size={27} />
                  </span>
                  <i />
                </div>
                <b>Air flow</b>
                <small>{fan ? "Speed 2" : "Off"}</small>
              </button>
            </div>
            <div className="temperature-control">
              <button onClick={() => setTemperature((v) => Math.max(16, v - 1))}>
                <Icon name="minus" />
              </button>
              <div>
                <span>Target temperature</span>
                <strong>{temperature}°C</strong>
              </div>
              <button onClick={() => setTemperature((v) => Math.min(30, v + 1))}>
                <Icon name="plus" />
              </button>
            </div>
          </div>
        )}

        {screen === "music" && (
          <div className="screen detail-screen music-screen">
            {titleBar("Sounds", "Ship's radio")}
            <div className={`album-art ${playing ? "is-playing" : ""}`}>
              <div className="record-lines" />
              <div className="album-center">
                <Icon name="music" size={35} />
              </div>
            </div>
            <div className="track-info">
              <span>DESK RADIO</span>
              <h2>Slow Sunday</h2>
              <p>Lo-Fi Fruits Music</p>
            </div>
            <div className="track-progress">
              <i />
              <span>
                <b>1:42</b>
                <b>3:18</b>
              </span>
            </div>
            <div className="player-controls">
              <button>
                <Icon name="back" size={27} />
              </button>
              <button className="player-main" onClick={() => setPlaying(!playing)}>
                <Icon name={playing ? "pause" : "play"} size={31} />
              </button>
              <button>
                <Icon name="chevron" size={27} />
              </button>
            </div>
          </div>
        )}

        {screen === "settings" && (
          <div className="screen detail-screen">
            {titleBar("Settings", "Engine room")}
            <div className="settings-list">
              <div className="setting-range">
                <div className="setting-heading">
                  <span className="setting-symbol">
                    <Icon name="lantern" />
                  </span>
                  <span>
                    <b>Brightness</b>
                    <small>Display intensity</small>
                  </span>
                  <strong>{brightness}%</strong>
                </div>
                <input
                  aria-label="Brightness"
                  type="range"
                  min="20"
                  max="100"
                  value={brightness}
                  onChange={(e) => setBrightness(Number(e.target.value))}
                />
              </div>
              <button className="setting-row" onClick={() => open("wifi-settings")}>
                <span className="setting-symbol">
                  <Icon name="wifi" />
                </span>
                <span>
                  <b>Wi-Fi</b>
                  <small>{wifiNetwork}</small>
                </span>
                <em>{wifiConnected ? "Connected" : "Setup"}</em>
                <Icon name="chevron" size={20} />
              </button>
              <button className="setting-row" onClick={() => open("sleep-settings")}>
                <span className="setting-symbol">
                  <Icon name="moon" />
                </span>
                <span>
                  <b>Sleep display</b>
                  <small>{sleepAfter === "Never" ? "Never sleeps" : `After ${sleepAfter}`}</small>
                </span>
                <Icon name="chevron" size={20} />
              </button>
              <button className="setting-row" onClick={() => open("panel-info")}>
                <span className="setting-symbol">
                  <Icon name="scroll" />
                </span>
                <span>
                  <b>Panel info</b>
                  <small>ESP32-S3 - v1.0</small>
                </span>
                <Icon name="chevron" size={20} />
              </button>
            </div>
          </div>
        )}

        {screen === "wifi-settings" && (
          <div className={`screen detail-screen${deskKeyboardOpen ? " wifi-typing" : ""}`}>
            {titleBar("Wi-Fi", "Signal mast", () => {
              setDeskKeyboardOpen(false);
              setWifiPasswordSsid(null);
              open("settings");
            })}
            <div className="sub-settings wifi-body">
              <div className="wifi-current">
                <span className="setting-symbol">
                  <Icon name="wifi" />
                </span>
                <div>
                  <small>{wifiConnected ? "Connected to" : "Not connected"}</small>
                  <strong>{wifiConnected ? wifiNetwork : "Choose a network"}</strong>
                </div>
                <i className={wifiConnected ? "online" : ""} />
              </div>

              <span className="section-label">In range</span>
              <button
                className="secondary-setting-button wifi-scan"
                type="button"
                disabled={wifiScanning}
                onClick={() => {
                  setWifiScanning(true);
                  setWifiPasswordSsid(null);
                  setDeskKeyboardOpen(false);
                }}
              >
                {wifiScanning ? "Scanning..." : "Scan"}
              </button>
              <div className="wifi-list" aria-label="In-range Wi-Fi networks">
                {wifiNetworks.map((network) => {
                  const saved = wifiSaved.includes(network.name);
                  const clearLongPress = () => {
                    if (wifiLongPress.current.timer !== null) {
                      window.clearTimeout(wifiLongPress.current.timer);
                      wifiLongPress.current.timer = null;
                    }
                  };
                  return (
                    <button
                      className={`wifi-ap${wifiNetwork === network.name && wifiConnected ? " is-current" : ""}`}
                      key={network.name}
                      type="button"
                      onContextMenu={(event) => event.preventDefault()}
                      onPointerDown={() => {
                        wifiLongPress.current.fired = false;
                        clearLongPress();
                        wifiLongPress.current.timer = window.setTimeout(() => {
                          wifiLongPress.current.fired = true;
                          wifiLongPress.current.timer = null;
                          setWifiSetupSsid(network.name);
                          setWifiPasswordSsid(null);
                          setDeskKeyboardOpen(false);
                        }, 500);
                      }}
                      onPointerUp={clearLongPress}
                      onPointerLeave={clearLongPress}
                      onPointerCancel={clearLongPress}
                      onClick={() => {
                        if (wifiLongPress.current.fired) {
                          wifiLongPress.current.fired = false;
                          return;
                        }
                        if (saved || network.open) {
                          setWifiNetwork(network.name);
                          setWifiConnected(true);
                          setWifiPassword("");
                          setWifiPasswordSsid(null);
                          setDeskKeyboardOpen(false);
                          if (!saved) {
                            setWifiSaved((prev) =>
                              prev.includes(network.name) ? prev : [...prev, network.name],
                            );
                          }
                          return;
                        }
                        setWifiNetwork(network.name);
                        setWifiConnected(false);
                        setWifiPassword("");
                        setWifiPasswordSsid(network.name);
                        setDeskKeyboardOpen(true);
                      }}
                    >
                      <span className="setting-symbol">
                        <Icon name="wifi" />
                      </span>
                      <span>
                        <b>{network.name}</b>
                        <small>
                          {network.signal} signal
                          {saved ? " - Saved" : network.open ? " - Open" : " - Secured"}
                        </small>
                      </span>
                      <Icon name={saved || network.open ? "check" : "lock"} size={18} />
                    </button>
                  );
                })}
              </div>
            </div>
            {wifiPasswordSsid !== null && (
              <div className="wifi-sheet">
                <div className="wifi-form">
                  <label htmlFor="wifi-password">Password for {wifiPasswordSsid}</label>
                  <input
                    id="wifi-password"
                    type="password"
                    value={wifiPassword}
                    placeholder="Enter network password"
                    onChange={(event) => setWifiPassword(event.target.value)}
                    onFocus={() => setDeskKeyboardOpen(true)}
                    onPointerDown={() => setDeskKeyboardOpen(true)}
                  />
                </div>
                <div className="wifi-sheet-actions">
                  <button
                    className="secondary-setting-button"
                    onClick={() => {
                      setWifiPasswordSsid(null);
                      setDeskKeyboardOpen(false);
                      setWifiPassword("");
                    }}
                  >
                    Cancel
                  </button>
                  <button
                    className="primary-setting-button"
                    disabled={!wifiPassword}
                    onClick={() => {
                      setWifiConnected(true);
                      setWifiSaved((prev) =>
                        prev.includes(wifiPasswordSsid) ? prev : [...prev, wifiPasswordSsid],
                      );
                      setWifiPasswordSsid(null);
                      setDeskKeyboardOpen(false);
                      setWifiPassword("");
                    }}
                  >
                    <Icon name="wifi" size={20} />
                    Connect
                  </button>
                </div>
              </div>
            )}
            {deskKeyboardOpen && <DeskKeyboard onClose={() => setDeskKeyboardOpen(false)} />}
            {wifiSetupSsid !== null && (
              <div
                className="confirm-scrim"
                role="dialog"
                aria-modal="true"
                aria-label={`${wifiSetupSsid} setup`}
                onClick={() => setWifiSetupSsid(null)}
              >
                <div className="confirm-card wifi-setup-card" onClick={(event) => event.stopPropagation()}>
                  <button
                    className="icon-button wifi-setup-close"
                    type="button"
                    aria-label="Close"
                    onClick={() => setWifiSetupSsid(null)}
                  >
                    <Icon name="close" size={18} />
                  </button>
                  <span className="confirm-icon">
                    <Icon name="wifi" size={22} />
                  </span>
                  <b>{wifiSetupSsid}</b>
                  <small>Network setup</small>
                  {(wifiSaved.includes(wifiSetupSsid) ||
                    (wifiConnected && wifiNetwork === wifiSetupSsid)) && (
                    <button
                      className="wifi-setup-forget"
                      type="button"
                      onClick={() => {
                        const ssid = wifiSetupSsid;
                        setWifiSaved((prev) => prev.filter((name) => name !== ssid));
                        if (wifiNetwork === ssid) {
                          setWifiConnected(false);
                        }
                        setWifiSetupSsid(null);
                      }}
                    >
                      Forget
                    </button>
                  )}
                </div>
              </div>
            )}
          </div>
        )}

        {screen === "sleep-settings" && (
          <div className="screen detail-screen">
            {titleBar("Sleep display", "Night watch", () => open("settings"))}
            <div className="sub-settings sleep-body">
              <div className="sleep-hero">
                <span>
                  <Icon name="moon" size={32} />
                </span>
                <div>
                  <small>Display turns off</small>
                  <strong>{sleepAfter === "Never" ? "Never" : `After ${sleepAfter}`}</strong>
                </div>
              </div>
              <span className="section-label">Sleep after</span>
              <button className="sleep-options" onClick={() => open("sleep-timeout")}>
                <span>
                  <b>Screen timeout</b>
                  <small>Choose when the display sleeps</small>
                </span>
                <strong>{sleepAfter}</strong>
                <Icon name="chevron" size={22} />
              </button>
              <span className="section-label">Idle after</span>
              <button className="sleep-options" onClick={() => open("idle-timeout")}>
                <span>
                  <b>Idle timeout</b>
                  <small>Show weather when unused</small>
                </span>
                <strong>{idleAfter}</strong>
                <Icon name="chevron" size={22} />
              </button>
              <button className="toggle-setting" onClick={() => setNightDim(!nightDim)}>
                <span className="setting-symbol">
                  <Icon name="moon" />
                </span>
                <span>
                  <b>Night dimming</b>
                  <small>Lower brightness after 10 PM</small>
                </span>
                <i className={nightDim ? "on" : ""}>
                  <u />
                </i>
              </button>
              <div className="sleep-note">
                <Icon name="spark" size={18} />
                <p>Tap the screen once to wake DeskDeck.</p>
              </div>
            </div>
          </div>
        )}

        {screen === "sleep-timeout" && (
          <div className="screen detail-screen">
            {titleBar("Screen timeout", "Night watch", () => open("sleep-settings"))}
            <div className="timeout-select">
              <div className="timeout-intro">
                <Icon name="hourglass" size={25} />
                <p>Select how long DeskDeck waits before turning off the display.</p>
              </div>
              <div className="timeout-list">
                {timeoutOptions.map(([option, description]) => (
                  <button
                    className={sleepAfter === option ? "selected" : ""}
                    key={option}
                    onClick={() => {
                      setSleepAfter(option);
                      open("sleep-settings");
                    }}
                  >
                    <span>
                      <b>{option}</b>
                      <small>{description}</small>
                    </span>
                    <i>{sleepAfter === option && <Icon name="check" size={16} />}</i>
                  </button>
                ))}
              </div>
            </div>
          </div>
        )}

        {screen === "idle-timeout" && (
          <div className="screen detail-screen">
            {titleBar("Idle timeout", "Night watch", () => open("sleep-settings"))}
            <div className="timeout-select">
              <div className="timeout-intro">
                <Icon name="hourglass" size={25} />
                <p>Select how long DeskDeck waits with no touch before showing weather.</p>
              </div>
              <div className="timeout-list">
                {idleTimeoutOptions.map(([option, description]) => (
                  <button
                    className={idleAfter === option ? "selected" : ""}
                    key={option}
                    onClick={() => {
                      setIdleAfter(option);
                      open("sleep-settings");
                    }}
                  >
                    <span>
                      <b>{option}</b>
                      <small>{description}</small>
                    </span>
                    <i>{idleAfter === option && <Icon name="check" size={16} />}</i>
                  </button>
                ))}
              </div>
            </div>
          </div>
        )}

        {screen === "panel-info" && (
          <div className="screen detail-screen">
            {titleBar("Panel info", "Ship's papers", () => open("settings"))}
            <div className="sub-settings panel-info-body">
              <div className="panel-identity">
                <span>
                  <Icon name="wrench" size={33} />
                </span>
                <div>
                  <small>DESK PANEL</small>
                  <h2>DeskDeck</h2>
                  <p>ESP32-S3 - 480x480</p>
                </div>
              </div>
              <div className="info-list">
                {[
                  ["Firmware", "v1.0.0"],
                  ["Wi-Fi", wifiConnected ? `${wifiNetwork} (-52 dBm)` : "Not connected"],
                  ["IP address", wifiConnected ? "192.168.1.47" : "--"],
                  ["Uptime", "3d 7h 20m"],
                  ["Free memory", "4.3 MB free"],
                ].map(([label, value]) => (
                  <div className="info-row" key={label}>
                    <span>{label}</span>
                    <strong>{value}</strong>
                  </div>
                ))}
              </div>
              <button className="primary-setting-button panel-reboot" type="button">
                Reboot
              </button>
            </div>
          </div>
        )}

        {pendingDeleteId !== null && (
          <div className="confirm-scrim" role="dialog" aria-modal="true" aria-label="Remove camera?">
            <div className="confirm-card">
              <span className="confirm-icon">
                <Icon name="camera" size={22} />
              </span>
              <b>Remove camera?</b>
              <small>This removes its saved connection settings.</small>
              <div className="confirm-actions">
                <button className="secondary-setting-button" onClick={() => setPendingDeleteId(null)}>
                  Cancel
                </button>
                <button
                  className="primary-setting-button"
                  onClick={() => {
                    const instanceId = pendingDeleteId;
                    setAddedButtons((buttons) =>
                      buttons.filter((button) => button.instanceId !== instanceId),
                    );
                    setLauncherOrder((order) => order.filter((id) => id !== `camera-${instanceId}`));
                    setPendingDeleteId(null);
                  }}
                >
                  Remove
                </button>
              </div>
            </div>
          </div>
        )}
    </>
  );

  return (
    <main className="stage">
      <section
        className={`panel screen-${screen}${swipeDx > 0 || swipeSettling ? " swiping" : ""}${swipeSettling ? " swipe-settle" : ""}${swipeDx >= SWIPE_COMMIT ? " swipe-armed" : ""}${noEnter ? " no-enter" : ""}`}
        style={{ "--brightness": brightness / 100, "--swipe": `${swipeDx}px`, "--swipe-f": swipeDx / 480 } as React.CSSProperties}
        onPointerDownCapture={onSwipeDown}
        onPointerMove={onSwipeMove}
        onPointerUp={onSwipeUp}
        onPointerCancel={onSwipeUp}
        onClickCapture={(e) => {
          if (Date.now() < suppressClickUntil.current && swipeSettling) {
            e.stopPropagation();
            e.preventDefault();
          }
        }}
      >
        {(swipeDx > 0 || swipeSettling) && (
          <div className="swipe-under" aria-hidden="true">
            {renderScreens(BACK_TO[screen] ?? "home")}
          </div>
        )}
        {renderScreens(screen)}
        {screen !== "home" && !focusFullMode && backRef.current && (
          <>
            {edgeHintsLeft > 0 && swipeDx === 0 && !noEnter && (
              <div className="edge-hint" key={screen} aria-hidden="true" onAnimationEnd={() => setEdgeHintsLeft((n) => Math.max(0, n - 1))}>
                <svg viewBox="0 0 24 24"><path d="M9 5 L16 12 L9 19" /></svg>
              </div>
            )}
          </>
        )}
      </section>
    </main>
  );
}
