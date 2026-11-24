import { useEffect, useRef, useState } from "react";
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
    lock: (
      <>
        <rect x="6" y="11" width="12" height="10" rx="2" />
        <path d="M8 11V8a4 4 0 0 1 8 0v3" />
      </>
    ),
    minus: <path d="M5 12h14" />,
    moon: <path d="M20 15.5A8 8 0 0 1 8.5 4 8.5 8.5 0 1 0 20 15.5Z" />,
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
      <>
        <path d="M5 9.5a11 11 0 0 1 14 0M8 13a6 6 0 0 1 8 0" />
        <circle cx="12" cy="17" r=".8" fill="currentColor" stroke="none" />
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
  { id: "camera", label: "Camera", description: "View a Pi camera stream", icon: "camera" },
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
          <div
            className="weather-art"
            data-kind={weatherScreenKind(live, place, weatherWeek[dayIndex].code)}
            data-night={night ? "1" : "0"}
            aria-hidden="true"
          >
            <i className="weather-art-sun" />
            <svg
              className="weather-art-moon"
              viewBox="0 0 24 24"
              fill="none"
              aria-hidden="true"
            >
              <defs>
                <radialGradient id="wx-moon-fill" cx="62%" cy="32%">
                  <stop offset="0%" stopColor="#fff8e6" />
                  <stop offset="55%" stopColor="#f2e4b0" />
                  <stop offset="100%" stopColor="#c8b46a" />
                </radialGradient>
                <mask id="wx-moon-phase">
                  <circle cx="13" cy="12" r="9" fill="#fff" />
                  <circle cx="6.4" cy="11.2" r="8.7" fill="#000" />
                </mask>
              </defs>
              <circle
                cx="13"
                cy="12"
                r="9"
                fill="url(#wx-moon-fill)"
                mask="url(#wx-moon-phase)"
              />
            </svg>
            <i className="weather-art-cloud" />
            <i className="weather-art-cloud weather-art-cloud-2" />
            <span className="weather-art-rain">
              <i />
              <i />
              <i />
            </span>
            <svg
              className="weather-art-bolt"
              viewBox="0 0 20 34"
              aria-hidden="true"
            >
              <path
                d="M12.2 1.2 3.4 18.8h6.4L7.2 32.6 17.8 14.2H11.6L15.4 1.2Z"
                fill="#f5d547"
              />
            </svg>
          </div>
        </div>
      </div>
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
  if (
    hash === "idle-weather" ||
    hash === "sleep-settings" ||
    hash === "idle-timeout"
  ) {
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
  const [trackedMinutes, setTrackedMinutes] = useState(125);
  const [dailyGoal, setDailyGoal] = useState(150);
  const [autoBreak, setAutoBreak] = useState(true);
  const [focusFullMode, setFocusFullMode] = useState(false);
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
  const [launcherOrder, setLauncherOrder] = useState(["focus", "weather", "music", "settings", "add"]);
  const [editMode, setEditMode] = useState(false);
  const [pendingDeleteId, setPendingDeleteId] = useState<number | null>(null);
  const [draggingAppId, setDraggingAppId] = useState<string | null>(null);
  const [dragPoint, setDragPoint] = useState<{ x: number; y: number } | null>(null);
  const carousel = useRef<HTMLDivElement>(null);
  const dragStart = useRef<{ x: number; scrollLeft: number } | null>(null);
  const didDrag = useRef(false);
  const suppressClickUntil = useRef(0);
  const nextAddedButtonId = useRef(1);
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
    setScreen(next);
    setRunning(false);
    setFocusFullMode(false);
    setDeskKeyboardOpen(false);
  };

  const weatherLive = wifiConnected && weatherPlace.length > 0;

  const goHome = () => {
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
    {
      id: "music",
      label: "Music",
      icon: "music" as IconName,
      className: "gray",
      removable: false,
      onClick: () => open("music"),
    },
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
      id: "add",
      label: "Add",
      icon: "plus" as IconName,
      className: "gray",
      removable: false,
      onClick: () => open("add"),
    },
  ];
  const orderedLauncherItems = [...launcherItems].sort(
    (a, b) => launcherOrder.indexOf(a.id) - launcherOrder.indexOf(b.id),
  );
  const launcherPages = Array.from(
    { length: Math.ceil(orderedLauncherItems.length / 6) },
    (_, index) => orderedLauncherItems.slice(index * 6, index * 6 + 6),
  );
  const draggingLauncherItem = orderedLauncherItems.find(({ id }) => id === draggingAppId);

  const status = !focusFullMode && screen !== "idle-weather" && (
    <header className="status-bar">
      <time>
        {pad(now.getHours())}:{pad(now.getMinutes())}
      </time>
      <div className="status-right">
        {wifiConnected && <span className="status-wifi"><Icon name="wifi" size={17} /></span>}
        <span className="battery">
          <i />
        </span>
      </div>
    </header>
  );

  const titleBar = (title: string, eyebrow: string, onBack = goHome) => (
    <div className="title-bar">
      <button className="icon-button" onClick={onBack} aria-label="Go back">
        <Icon name="back" />
      </button>
      <div>
        <span>{eyebrow}</span>
        <h1>{title}</h1>
      </div>
      <div className="title-spacer" />
    </div>
  );

  return (
    <main className="stage">
      <section
        className={`panel screen-${screen}`}
        style={{ "--brightness": brightness / 100 } as React.CSSProperties}
      >
        {status}

        {screen === "home" && (
          <div className="screen home-screen">
            <div className="welcome">
              <div>
                <span className="eyebrow">Good afternoon</span>
                <h1 style={{ transform: "translateY(4px)" }}>DeskDeck</h1>
              </div>
              {editMode ? (
                <button
                  className="edit-done"
                  onClick={() => {
                    setEditMode(false);
                    setDraggingAppId(null);
                    setDragPoint(null);
                  }}
                >
                  Done
                </button>
              ) : (
                <button className="weather" type="button" onClick={() => open("weather")}>
                  <Icon
                    name={weatherLive ? weatherIconFor(weatherWeek[0].code) : "cloud"}
                    size={17}
                  />
                  <b>{weatherLive ? "32°" : "--"}</b>
                </button>
              )}
            </div>

            <div
              className="carousel"
              ref={carousel}
              onScroll={handleScroll}
              onPointerDown={startDrag}
              onPointerMove={moveDrag}
              onPointerUp={endDrag}
              onPointerCancel={endDrag}
              onClickCapture={blockDraggedClick}
            >
              {launcherPages.map((items, pageIndex) => (
                <div
                  className="app-page launcher-page"
                  style={pageIndex === 0 ? { paddingTop: 4, paddingBottom: 4 } : undefined}
                  key={pageIndex}
                >
                  {items.map((item) => (
                    <div
                      className={`launcher-cell ${editMode ? "is-editing" : ""} ${
                        draggingAppId === item.id ? "is-dragging" : ""
                      }`}
                      data-launcher-id={item.id}
                      onPointerDown={(event) => startAppPress(event, item.id)}
                      onPointerMove={moveApp}
                      onPointerUp={finishAppPress}
                      onPointerCancel={finishAppPress}
                      key={item.id}
                    >
                      <button
                        className={`launcher-app ${item.className}`}
                        onClick={() => {
                          if (!editMode) item.onClick();
                        }}
                      >
                        <span>
                          <Icon name={item.icon} size={30} />
                        </span>
                        <b>{item.label}</b>
                        {"status" in item && item.status && <i className="status-dot" />}
                      </button>
                      {editMode && item.removable && (
                        <button
                          className="launcher-delete"
                          aria-label={`Delete ${item.label}`}
                          onPointerDown={(event) => event.stopPropagation()}
                          onClick={() => {
                            setPendingDeleteId("instanceId" in item ? item.instanceId : null);
                          }}
                        >
                          <Icon name="minus" size={16} />
                        </button>
                      )}
                    </div>
                  ))}
                </div>
              ))}
            </div>
            {dragPoint && draggingLauncherItem && (
              <div
                className="launcher-drag-ghost"
                style={{ left: dragPoint.x, top: dragPoint.y }}
                aria-hidden="true"
              >
                <span>
                  <Icon name={draggingLauncherItem.icon} size={30} />
                </span>
                <b>{draggingLauncherItem.label}</b>
              </div>
            )}
          </div>
        )}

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
            <div className="title-bar weather-chrome">
              <button className="icon-button" onClick={goHome} aria-label="Go back">
                <Icon name="back" />
              </button>
              <div className="title-spacer" />
              <button
                className="icon-button"
                onClick={() => {
                  setWeatherQuery("");
                  setWeatherHits([]);
                  setDeskKeyboardOpen(false);
                  open("weather-settings");
                }}
                aria-label="Weather settings"
              >
                <Icon name="settings" size={20} />
              </button>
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
          <div className={`screen detail-screen${deskKeyboardOpen ? " city-typing" : ""}`}>
            {titleBar("City", "Weather", () => {
              setDeskKeyboardOpen(false);
              open("weather");
            })}
            <div className="wifi-form city-search-form">
              <label htmlFor="weather-city">Search city</label>
              <input
                id="weather-city"
                value={weatherQuery}
                placeholder="Ho Chi Minh City"
                onChange={(event) => {
                  setWeatherQuery(event.target.value);
                  setWeatherHits([]);
                }}
                onFocus={() => setDeskKeyboardOpen(true)}
                onPointerDown={() => setDeskKeyboardOpen(true)}
              />
            </div>
            <button
              className="primary-setting-button city-search-button"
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
              Search
            </button>
            <div className="sub-settings wifi-body">
              <span className="section-label">Matches</span>
              <div className="wifi-list" aria-label="City matches">
                {weatherHits.length === 0 ? (
                  <div className="weather-empty">
                    <small>{weatherQuery.trim() ? "No matches yet - search a city name." : "Type a city, then Search."}</small>
                  </div>
                ) : (
                  weatherHits.map((hit) => (
                    <button
                      className="wifi-ap"
                      key={hit.name}
                      type="button"
                      onClick={() => {
                        setWeatherPlace(hit.name);
                        setDeskKeyboardOpen(false);
                        open("weather");
                      }}
                    >
                      <span className="setting-symbol">
                        <Icon name="sun" />
                      </span>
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
            {titleBar("Add camera", "Camera setup")}
            <div className="sub-settings camera-setup-fields">
              <div className="wifi-form"><label>Camera name</label><input value={cameraName} onChange={(event) => setCameraName(event.target.value)} onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>Pi IP or hostname</label><input defaultValue="10.10.30.104" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>Port</label><input defaultValue="8081" inputMode="numeric" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>MJPEG path</label><input defaultValue="/" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>Username (optional)</label><input placeholder="MotionEye username" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
              <div className="wifi-form"><label>Password (optional)</label><input placeholder="••••••••" type="password" onFocus={() => setDeskKeyboardOpen(true)} onPointerDown={() => setDeskKeyboardOpen(true)} /></div>
            </div>
            <div className="camera-setup-footer">
              {cameraTestStatus && <small className="camera-test-feedback">{cameraTestStatus}</small>}
              <div className="camera-setup-actions">
                <button className="secondary-setting-button" onClick={() => setCameraTestStatus("Connection test is available on the DeskDECK device")}>Test connection</button>
                <button className="primary-setting-button" onClick={() => {
                  if (!cameraName.trim()) return;
                  const instanceId = nextAddedButtonId.current++;
                  setAddedButtons((buttons) => [...buttons, { instanceId, type: "camera", active: false, label: cameraName.trim() }]);
                  setLauncherOrder((order) => [...order.filter((id) => id !== "add"), `camera-${instanceId}`, "add"]);
                  goHome();
                }}>Save camera</button>
              </div>
            </div>
            {deskKeyboardOpen && <DeskKeyboard onClose={() => setDeskKeyboardOpen(false)} />}
          </div>
        )}

        {screen === "camera-view" && (
          <div className="screen detail-screen">
            {titleBar(viewCameraName, "Live view", goHome)}
            <div className="camera-preview camera-preview-cover" aria-label="Live camera preview shown with centered cover crop">
              <div className="camera-scene" aria-hidden="true">
                <div className="camera-scene-window" />
                <div className="camera-scene-desk" />
                <div className="camera-scene-plant" />
              </div>
              <small className="camera-live-badge"><i /> LIVE · 640×480 · COVER</small>
            </div>
          </div>
        )}

        {screen === "focus" && (
          <div
            className="screen detail-screen focus-screen"
            onPointerDown={registerFocusInteraction}
          >
            <div className="title-bar">
              <button className="icon-button" onClick={goHome} aria-label="Back to home">
                <Icon name="back" />
              </button>
              <div>
                <span>Pomodoro</span>
                <h1>Focus</h1>
              </div>
              <button
                className="icon-button focus-settings-button"
                onClick={() => open("focus-settings")}
                aria-label="Focus settings"
              >
                <Icon name="settings" size={20} />
              </button>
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
                  {tab}
                </button>
              ))}
            </nav>

            {focusTab === "timer" && (
              <div className="focus-view timer-view">
                <div className="timer-wrap">
                  <div
                    className="timer-orbit"
                    style={
                      {
                        "--progress": `${(seconds / (sessionLength * 60)) * 360}deg`,
                      } as React.CSSProperties
                    }
                  >
                    <div className="timer-face">
                      <span>
                        {running
                          ? "Stay Focused"
                          : seconds === 0
                            ? "Nice work"
                            : seconds < sessionLength * 60
                              ? "Paused"
                              : "Ready to Focus"}
                      </span>
                      <strong>
                        {pad(Math.floor(seconds / 60))}
                        <em>:</em>
                        {pad(seconds % 60)}
                      </strong>
                      <small className="long-break-countdown">
                        <span>Long break</span>
                        <span>in {4 - (completedSessions % 4)}</span>
                      </small>
                    </div>
                  </div>
                </div>
                <div className="focus-actions">
                  <button
                    className="start-button"
                    onClick={() => {
                      if (seconds === 0) setSeconds(sessionLength * 60);
                      setRunning(!running);
                    }}
                  >
                    <Icon name={running ? "pause" : "play"} size={25} />
                    <span>
                      {running
                        ? "Pause"
                        : seconds === 0
                          ? "Again"
                          : seconds < sessionLength * 60
                            ? "Resume"
                            : "Start"}
                    </span>
                  </button>
                </div>
              </div>
            )}

            {focusTab === "today" && (
              <div className="focus-view stats-view">
                <div className="today-hero">
                  <div>
                    <span>Focused today</span>
                    <strong>
                      {Math.floor(trackedMinutes / 60)}h {trackedMinutes % 60}m
                    </strong>
                    <small>{completedSessions} sessions completed</small>
                  </div>
                  <div
                    className="goal-ring"
                    style={
                      {
                        "--goal": `${Math.min(100, (trackedMinutes / dailyGoal) * 100) * 3.6}deg`,
                      } as React.CSSProperties
                    }
                  >
                    <b>{Math.round((trackedMinutes / dailyGoal) * 100)}%</b>
                    <small>GOAL</small>
                  </div>
                </div>
                <div className="focus-metrics">
                  <div>
                    <span>Current streak</span>
                    <strong>4 days</strong>
                    <small>Personal best: 9</small>
                  </div>
                  <div>
                    <span>Best session</span>
                    <strong>45 min</strong>
                    <small>Today at 10:05</small>
                  </div>
                </div>
                <div className="recent-block">
                  <div className="stats-heading">
                    <span>Recent sessions</span>
                    <b>{dailyGoal} min goal</b>
                  </div>
                  {[
                    ["11:40", "45 min"],
                    ["10:05", "25 min"],
                    ["09:20", "25 min"],
                  ].map(([time, duration], index) => (
                    <div className="recent-session" key={time}>
                      <i>
                        <Icon name="check" size={14} />
                      </i>
                      <span>
                        <b>Focus session</b>
                        <small>{time}</small>
                      </span>
                      <strong>
                        {index === 0 && trackedMinutes < 45 ? `${trackedMinutes} min` : duration}
                      </strong>
                    </div>
                  ))}
                </div>
              </div>
            )}

            {focusTab === "week" && (
              <div className="focus-view stats-view">
                <div className="week-summary">
                  <div>
                    <span>This week</span>
                    <strong>
                      {Math.floor(weeklyMinutes / 60)}h {weeklyMinutes % 60}m
                    </strong>
                  </div>
                  <em>+12% vs last week</em>
                </div>
                <div className="week-chart">
                  {weekData.map(({ day, minutes }, index) => (
                    <div className={index === todayIndex ? "today" : ""} key={`${day}-${index}`}>
                      <span>
                        <i
                          style={{
                            height: `${Math.max(5, (minutes / Math.max(...weekData.map((item) => item.minutes))) * 100)}%`,
                          }}
                        />
                      </span>
                      <b>{day}</b>
                    </div>
                  ))}
                </div>
                <div className="weekly-goal">
                  <div className="stats-heading">
                    <span>Weekly goal</span>
                    <b>{weeklyMinutes} / 600 min</b>
                  </div>
                  <span>
                    <i style={{ width: `${Math.min(100, (weeklyMinutes / 600) * 100)}%` }} />
                  </span>
                </div>
                <div className="focus-metrics weekly-metrics">
                  <div>
                    <span>Daily average</span>
                    <strong>{Math.round(weeklyMinutes / 7)} min</strong>
                  </div>
                  <div>
                    <span>Best day</span>
                    <strong>Wednesday</strong>
                  </div>
                </div>
              </div>
            )}

            {focusFullMode && (
              <button
                className="focus-full-mode"
                onClick={registerFocusInteraction}
                aria-label="Exit full focus mode"
              >
                <div className="full-focus-display">
                  <div className="split-focus-time">
                    <strong>{pad(Math.floor(seconds / 60))}</strong>
                    <i />
                    <div>
                      <span>Seconds</span>
                      <b>{pad(seconds % 60)}</b>
                      <small>remaining</small>
                    </div>
                  </div>
                  <div className="split-focus-meta">
                    <span>Focus session {(completedSessions % 4) + 1}</span>
                    <small>Tap to return</small>
                  </div>
                  <div className="full-focus-progress">
                    <i
                      style={{
                        width: `${Math.min(100, (1 - seconds / (sessionLength * 60)) * 100)}%`,
                      }}
                    />
                  </div>
                </div>
              </button>
            )}
          </div>
        )}

        {screen === "focus-settings" && (
          <div className="screen detail-screen">
            {titleBar("Focus Settings", "Pomodoro", () => open("focus"))}
            <div className="sub-settings focus-settings-list">
              <div className="focus-setting-hero">
                <Icon name="focus" size={31} />
                <div>
                  <small>YOUR ROUTINE</small>
                  <strong>{sessionLength} / 5 / 15</strong>
                  <span>Focus - Short Break - Long Break</span>
                </div>
              </div>
              <span className="section-label">Focus duration</span>
              <div className="duration-options">
                {[15, 25, 45].map((minutes) => (
                  <button
                    className={sessionLength === minutes ? "selected" : ""}
                    key={minutes}
                    onClick={() => setFocusLength(minutes)}
                  >
                    {minutes} min
                  </button>
                ))}
              </div>
              <span className="section-label">Daily goal</span>
              <div className="goal-stepper">
                <button onClick={() => setDailyGoal((goal) => Math.max(30, goal - 30))}>
                  <Icon name="minus" />
                </button>
                <div>
                  <strong>{dailyGoal} min</strong>
                  <small>
                    {Math.floor(dailyGoal / 60)}h {dailyGoal % 60}m per day
                  </small>
                </div>
                <button onClick={() => setDailyGoal((goal) => Math.min(480, goal + 30))}>
                  <Icon name="plus" />
                </button>
              </div>
              <button className="toggle-setting" onClick={() => setAutoBreak(!autoBreak)}>
                <span className="setting-symbol">
                  <Icon name="clock" />
                </span>
                <span>
                  <b>Auto-start breaks</b>
                  <small>Begin breaks after focus ends</small>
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
            {titleBar("My room", "Room controls")}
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
            {titleBar("Sounds", "Now playing")}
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
            {titleBar("Settings", "Panel controls")}
            <div className="settings-list">
              <div className="setting-range">
                <div className="setting-heading">
                  <span className="setting-symbol">
                    <Icon name="sun" />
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
                  <Icon name="info" />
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
            {titleBar("Wi-Fi", "Connectivity", () => {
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
            {titleBar("Sleep display", "Power control", () => open("settings"))}
            <div className="sub-settings">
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
            {titleBar("Screen timeout", "Sleep display", () => open("sleep-settings"))}
            <div className="timeout-select">
              <div className="timeout-intro">
                <Icon name="clock" size={25} />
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
            {titleBar("Idle timeout", "Sleep display", () => open("sleep-settings"))}
            <div className="timeout-select">
              <div className="timeout-intro">
                <Icon name="clock" size={25} />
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
            {titleBar("Panel info", "About DeskDeck", () => open("settings"))}
            <div className="sub-settings panel-info-body">
              <div className="panel-identity">
                <span>
                  <Icon name="info" size={33} />
                </span>
                <div>
                  <small>DESK PANEL</small>
                  <h2>DeskDeck</h2>
                  <p>ESP32-S3 - 480 × 480</p>
                </div>
              </div>
              <div className="info-list">
                {[
                  ["Software", "DeskDeck OS 1.0.0"],
                  ["Processor", "ESP32-S3 - Dual-core"],
                  ["Memory", "8 MB PSRAM"],
                  ["Display", "4.0 inch - 480 × 480"],
                  ["Network", wifiConnected ? wifiNetwork : "Not connected"],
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

        {screen === "add" && (
          <div className="screen detail-screen">
            {titleBar("Add button", "Button library")}
            <div className="supported-button-list">
              {supportedButtons.map(({ id, label, description, icon }) => {
                const isSelected = selectedButtonType === id;
                return (
                  <button
                    className={isSelected ? "selected" : ""}
                    key={id}
                    onClick={() => setSelectedButtonType(id)}
                  >
                    <span>
                      <Icon name={icon} />
                    </span>
                    <div>
                      <b>{label}</b>
                      <small>{description}</small>
                    </div>
                  </button>
                );
              })}
            </div>
            <div className="add-confirm">
              <span>
                <Icon
                  name={supportedButtons.find(({ id }) => id === selectedButtonType)!.icon}
                  size={24}
                />
              </span>
              <div>
                <small>Selected device</small>
                <b>{supportedButtons.find(({ id }) => id === selectedButtonType)!.label}</b>
              </div>
              <button
                onClick={() => {
                  if (selectedButtonType === "camera") {
                    setCameraName("Office camera");
                    setCameraTestStatus("");
                    open("camera-setup");
                    return;
                  }
                  const instanceId = nextAddedButtonId.current++;
                  const launcherId = `${selectedButtonType}-${instanceId}`;
                  setAddedButtons((buttons) => [
                    ...buttons,
                    {
                      instanceId,
                      type: selectedButtonType,
                      active: false,
                    },
                  ]);
                  setLauncherOrder((order) => [
                    ...order.filter((id) => id !== "add"),
                    launcherId,
                    "add",
                  ]);
                  goHome();
                }}
              >
                <Icon name="check" size={18} />
                OK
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
      </section>
    </main>
  );
}
