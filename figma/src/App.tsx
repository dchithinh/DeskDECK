import { useEffect, useRef, useState } from "react";

type IconName =
  | "arrow"
  | "back"
  | "bulb"
  | "check"
  | "chevron"
  | "clock"
  | "fan"
  | "focus"
  | "home"
  | "minus"
  | "moon"
  | "music"
  | "pause"
  | "play"
  | "plus"
  | "settings"
  | "spark"
  | "sun"
  | "thermometer"
  | "wifi";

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
    check: <path d="m5 12 4 4L19 6" />,
    chevron: <path d="m9 18 6-6-6-6" />,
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
    spark: (
      <>
        <path d="m12 3 1.2 4.1L17 9l-3.8 1.9L12 15l-1.2-4.1L7 9l3.8-1.9L12 3Z" />
        <path d="m18 15 .7 2.3L21 18l-2.3.7L18 21l-.7-2.3L15 18l2.3-.7L18 15Z" />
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

const pad = (value: number) => String(value).padStart(2, "0");
const wifiNetworks = [
  { name: "Desk Network", signal: "Strong" },
  { name: "Home 5G", signal: "Strong" },
  { name: "Studio Guest", signal: "Good" },
];

export default function App() {
  const [screen, setScreen] = useState("home");
  const [page, setPage] = useState(0);
  const [now, setNow] = useState(new Date());
  const [seconds, setSeconds] = useState(25 * 60);
  const [running, setRunning] = useState(false);
  const [sessionLength, setSessionLength] = useState(25);
  const [lights, setLights] = useState(true);
  const [fan, setFan] = useState(false);
  const [temperature, setTemperature] = useState(23);
  const [playing, setPlaying] = useState(false);
  const [brightness, setBrightness] = useState(74);
  const [wifiNetwork, setWifiNetwork] = useState("Desk Network");
  const [wifiPassword, setWifiPassword] = useState("");
  const [wifiConnected, setWifiConnected] = useState(true);
  const [sleepAfter, setSleepAfter] = useState("10 min");
  const [nightDim, setNightDim] = useState(true);
  const carousel = useRef<HTMLDivElement>(null);
  const dragStart = useRef<{ x: number; scrollLeft: number } | null>(null);
  const didDrag = useRef(false);
  const suppressClickUntil = useRef(0);

  useEffect(() => {
    const clock = window.setInterval(() => setNow(new Date()), 1000);
    return () => window.clearInterval(clock);
  }, []);

  useEffect(() => {
    if (!running) return;
    const timer = window.setInterval(() => {
      setSeconds((value) => {
        if (value <= 1) {
          setRunning(false);
          return 0;
        }
        return value - 1;
      });
    }, 1000);
    return () => window.clearInterval(timer);
  }, [running]);

  const open = (next: string) => {
    setScreen(next);
    setRunning(false);
  };

  const goHome = () => {
    setScreen("home");
    setRunning(false);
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
    if (event.pointerType !== "mouse") return;
    const el = carousel.current;
    if (!el) return;
    dragStart.current = { x: event.clientX, scrollLeft: el.scrollLeft };
    didDrag.current = false;
  };

  const moveDrag = (event: React.PointerEvent<HTMLDivElement>) => {
    const el = carousel.current;
    if (!el || !dragStart.current) return;
    const distance = event.clientX - dragStart.current.x;
    if (Math.abs(distance) <= 5) return;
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

  const status = (
    <header className="status-bar">
      <time>
        {pad(now.getHours())}:{pad(now.getMinutes())}
      </time>
      <div className="status-right">
        <Icon name="wifi" size={17} />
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
              <div className="weather">
                <Icon name="sun" size={17} />
                <b>23°</b>
              </div>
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
              <div className="app-page launcher-page" style={{ paddingTop: 4, paddingBottom: 4 }}>
                <button className="launcher-app lime" onClick={() => open("focus")}>
                  <span>
                    <Icon name="focus" size={30} />
                  </span>
                  <b>Focus</b>
                </button>
                <button className="launcher-app blue" onClick={() => open("room")}>
                  <span>
                    <Icon name="home" size={30} />
                  </span>
                  <b>My room</b>
                </button>
                <button className="launcher-app pink" onClick={() => open("music")}>
                  <span>
                    <Icon name="music" size={30} />
                  </span>
                  <b>Sounds</b>
                </button>
                <button className="launcher-app gray" onClick={() => open("settings")}>
                  <span>
                    <Icon name="settings" size={30} />
                  </span>
                  <b>Settings</b>
                </button>
                <button className="launcher-app orange" onClick={() => open("focus")}>
                  <span>
                    <Icon name="clock" size={30} />
                  </span>
                  <b>Timer</b>
                </button>
                <button
                  className="launcher-app purple"
                  onClick={() => {
                    setLights(true);
                    setBrightness(35);
                  }}
                >
                  <span>
                    <Icon name="moon" size={30} />
                  </span>
                  <b>Evening</b>
                </button>
              </div>
              <div className="app-page launcher-page">
                <button className="launcher-app yellow" onClick={() => open("room")}>
                  <span>
                    <Icon name="sun" size={30} />
                  </span>
                  <b>Weather</b>
                </button>
                <button
                  className={`launcher-app ${lights ? "yellow" : "gray"}`}
                  onClick={() => setLights(!lights)}
                >
                  <span>
                    <Icon name="bulb" size={30} />
                  </span>
                  <b>Desk light</b>
                  <i className="status-dot" />
                </button>
                <button
                  className={`launcher-app ${fan ? "blue" : "gray"}`}
                  onClick={() => setFan(!fan)}
                >
                  <span>
                    <Icon name="fan" size={30} />
                  </span>
                  <b>Air flow</b>
                  <i className="status-dot" />
                </button>
                <button className="launcher-app mint" onClick={() => open("room")}>
                  <span>
                    <Icon name="thermometer" size={30} />
                  </span>
                  <b>Climate</b>
                </button>
                <button className="launcher-app coral" onClick={() => open("music")}>
                  <span>
                    <Icon name="play" size={30} />
                  </span>
                  <b>Radio</b>
                </button>
                <button className="launcher-app purple" onClick={() => open("add")}>
                  <span>
                    <Icon name="spark" size={30} />
                  </span>
                  <b>Scenes</b>
                </button>
              </div>
              <div className="app-page launcher-page">
                <button className="launcher-app orange" onClick={() => open("settings")}>
                  <span>
                    <Icon name="sun" size={30} />
                  </span>
                  <b>Display</b>
                </button>
                <button className="launcher-app pink" onClick={() => open("focus")}>
                  <span>
                    <Icon name="check" size={30} />
                  </span>
                  <b>Tasks</b>
                </button>
              </div>
            </div>
          </div>
        )}

        {screen === "focus" && (
          <div className="screen detail-screen">
            {titleBar("Focus", "Pomodoro timer")}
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
                    {running ? "Stay focused" : seconds === 0 ? "Nice work" : "Ready when you are"}
                  </span>
                  <strong>
                    {pad(Math.floor(seconds / 60))}
                    <em>:</em>
                    {pad(seconds % 60)}
                  </strong>
                  <small>Session {seconds === 0 ? "complete" : "01 of 04"}</small>
                </div>
              </div>
            </div>
            <div className="focus-presets">
              {[15, 25, 45].map((minutes) => (
                <button
                  className={sessionLength === minutes ? "selected" : ""}
                  key={minutes}
                  onClick={() => setFocusLength(minutes)}
                >
                  {minutes}m
                </button>
              ))}
            </div>
            <div className="focus-actions">
              <button
                className="round-button secondary"
                onClick={() => {
                  setSeconds(sessionLength * 60);
                  setRunning(false);
                }}
                aria-label="Reset timer"
              >
                <Icon name="clock" />
              </button>
              <button
                className="start-button"
                onClick={() => {
                  if (seconds === 0) setSeconds(sessionLength * 60);
                  setRunning(!running);
                }}
              >
                <Icon name={running ? "pause" : "play"} size={28} />
                <span>{running ? "Pause" : seconds === 0 ? "Again" : "Start"}</span>
              </button>
              <button
                className="round-button secondary"
                onClick={() => setSeconds((value) => Math.max(0, value - 60))}
                aria-label="Skip one minute"
              >
                <Icon name="chevron" />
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
                  <Icon name="settings" />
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
          <div className="screen detail-screen">
            {titleBar("Wi-Fi", "Connectivity", () => open("settings"))}
            <div className="sub-settings">
              <div className="wifi-current">
                <span className="setting-symbol">
                  <Icon name="wifi" />
                </span>
                <div>
                  <small>{wifiConnected ? "Connected to" : "Selected network"}</small>
                  <strong>{wifiNetwork}</strong>
                </div>
                <i className={wifiConnected ? "online" : ""} />
              </div>

              <span className="section-label">Available networks</span>
              <div className="wifi-select">
                <Icon name="wifi" size={22} />
                <label>
                  <select
                    aria-label="Available Wi-Fi networks"
                    value={wifiNetwork}
                    onChange={(event) => {
                      setWifiNetwork(event.target.value);
                      setWifiConnected(false);
                      setWifiPassword("");
                    }}
                  >
                    {wifiNetworks.map(({ name }) => (
                      <option value={name} key={name}>
                        {name}
                      </option>
                    ))}
                  </select>
                  <small>
                    {wifiNetworks.find(({ name }) => name === wifiNetwork)?.signal} signal - Secured
                  </small>
                </label>
                <Icon name="chevron" size={20} />
              </div>

              <div className="wifi-form">
                <label htmlFor="wifi-password">Password</label>
                <input
                  id="wifi-password"
                  type="password"
                  value={wifiPassword}
                  placeholder="Enter network password"
                  onChange={(event) => setWifiPassword(event.target.value)}
                />
              </div>
              <button
                className="primary-setting-button"
                onClick={() => setWifiConnected(true)}
                disabled={!wifiPassword && !wifiConnected}
              >
                <Icon name={wifiConnected ? "check" : "wifi"} size={20} />
                {wifiConnected ? "Connected" : "Connect"}
              </button>
            </div>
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
                {[
                  ["2 min", "Best for saving power"],
                  ["5 min", "Short idle time"],
                  ["10 min", "Recommended"],
                  ["30 min", "Keep controls visible"],
                  ["Never", "Display always stays on"],
                ].map(([option, description]) => (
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

        {screen === "panel-info" && (
          <div className="screen detail-screen">
            {titleBar("Panel info", "About DeskDeck", () => open("settings"))}
            <div className="sub-settings">
              <div className="panel-identity">
                <span>
                  <Icon name="settings" size={33} />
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
              <div className="system-ready">
                <i />
                <span>
                  <b>System ready</b>
                  <small>All services are running normally</small>
                </span>
              </div>
            </div>
          </div>
        )}

        {screen === "add" && (
          <div className="screen detail-screen">
            {titleBar("Add feature", "Customize")}
            <div className="add-feature-hero">
              <span>
                <Icon name="plus" size={34} />
              </span>
              <h2>Grow your panel</h2>
              <p>Choose a new shortcut to add to your home screen.</p>
            </div>
            <div className="feature-options">
              {[
                ["Weather", "Local forecast", "sun"],
                ["Calendar", "Today’s agenda", "clock"],
                ["Quick scene", "One-tap automation", "spark"],
              ].map(([title, text, icon]) => (
                <button key={title} onClick={goHome}>
                  <span>
                    <Icon name={icon as IconName} />
                  </span>
                  <div>
                    <b>{title}</b>
                    <small>{text}</small>
                  </div>
                  <Icon name="plus" size={20} />
                </button>
              ))}
            </div>
          </div>
        )}
      </section>
    </main>
  );
}
