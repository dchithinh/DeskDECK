/* Weather "Lookout" + City artwork for firmware (original designs, mirrors figma/src/App.tsx
   WeatherForecastView, WxBarometer, Helm and the City screen).
   Writes components/ui/src/ui_weather_art.{c,h}.
   Run: cd tools/weather_art && npm i && node generate.mjs
   Image formats:
   - A8: one-colour masks, recoloured at runtime (waves, rain and snow tiles).
   - RGB565A8: multi-colour art with soft edges (sun, clouds, ship, barometer, flags, ...).
   - RGB565: opaque art (the City screen sea strip). */
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { Resvg } from "@resvg/resvg-js";

const HERE = dirname(fileURLToPath(import.meta.url));
const ROOT = join(HERE, "..", "..");
const FONT = join(ROOT, "tools", "figma_fonts", "Fredoka-Bold.ttf");
const OUT_H = join(ROOT, "components", "ui", "src", "ui_weather_art.h");
const OUT_C = join(ROOT, "components", "ui", "src", "ui_weather_art.c");
const INK = "#142536";
const PREVIEW = process.env.WEATHER_ART_PREVIEW;

function resvg(svg, w) {
    return new Resvg(svg, {
        fitTo: { mode: "width", value: w },
        background: "rgba(0,0,0,0)",
        font: { fontFiles: [FONT], loadSystemFonts: false, defaultFontFamily: "Fredoka" },
    }).render();
}
function render(name, svg, w, h) {
    const r = resvg(svg, w);
    if (r.width !== w || r.height !== h) throw new Error(`${name}: size ${r.width}x${r.height} != ${w}x${h}`);
    if (PREVIEW) {
        mkdirSync(PREVIEW, { recursive: true });
        writeFileSync(join(PREVIEW, name + ".png"), r.asPng());
    }
    return r.pixels;
}
const svgOpen = (w, h, vb = `0 0 ${w} ${h}`, extra = "") =>
    `<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="${vb}" ${extra}>`;

/* ---- pixel conversion (resvg gives premultiplied RGBA) ---------------------------------- */
function toA8(rgba) { const o = Buffer.alloc(rgba.length / 4); for (let i = 0; i < o.length; i++) o[i] = rgba[i * 4 + 3]; return o; }
function toRGB565A8(rgba) {
    const n = rgba.length / 4; const o = Buffer.alloc(n * 3);
    for (let i = 0; i < n; i++) {
        const a = rgba[i * 4 + 3]; const un = (c) => (a ? Math.min(255, Math.round((c * 255) / a)) : 0);
        const r = un(rgba[i * 4]), g = un(rgba[i * 4 + 1]), b = un(rgba[i * 4 + 2]);
        const v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3); o[i * 2] = v & 0xff; o[i * 2 + 1] = v >> 8; o[n * 2 + i] = a;
    }
    return o;
}
function toRGB565(rgba) {
    const o = Buffer.alloc((rgba.length / 4) * 2);
    for (let i = 0, j = 0; i < rgba.length; i += 4, j += 2) {
        const v = ((rgba[i] >> 3) << 11) | ((rgba[i + 1] >> 2) << 5) | (rgba[i + 2] >> 3); o[j] = v & 0xff; o[j + 1] = v >> 8;
    }
    return o;
}

const items = [];
const defines = [];
function add(name, cf, w, h, svg) {
    const px = render(name, svg, w, h);
    const data = cf === "A8" ? toA8(px) : cf === "RGB565" ? toRGB565(px) : toRGB565A8(px);
    const bpp = cf === "A8" ? 1 : 2;
    items.push({ name, cf, w, h, data, stride: w * bpp });
}

/* ---- sun, moon (figma .wx-sun / .wx-moon: flat disc, hard inset shade, ink rim, glow) ---- */
function discSvg(d, ring, glows, fill, shade, sdx, sdy) {
    const size = d + 2 * glows[glows.length - 1][0];
    const c = size / 2, R = d / 2, r = R - ring;
    const g = glows.slice().reverse().map(([s, col]) => `<circle cx="${c}" cy="${c}" r="${R + s}" fill="${col}"/>`).join("");
    return `${svgOpen(size, size)}<defs><clipPath id="in"><circle cx="${c}" cy="${c}" r="${r}"/></clipPath></defs>
${g}<circle cx="${c}" cy="${c}" r="${R}" fill="${INK}"/>
<g clip-path="url(#in)"><circle cx="${c}" cy="${c}" r="${r}" fill="${shade}"/><circle cx="${c + sdx}" cy="${c + sdy}" r="${r}" fill="${fill}"/></g></svg>`;
}
add("ui_wx_sun", "RGB565A8", 110, 110,
    discSvg(58, 3.5, [[12, "rgba(255,234,140,.3)"], [26, "rgba(255,234,140,.12)"]], "#ffd84a", "#f5b72e", -8, -6));
add("ui_wx_moon", "RGB565A8", 74, 74, discSvg(50, 3.5, [[12, "rgba(255,243,196,.12)"]], "#fff3c4", "#e9d48a", -9, -5));

/* ---- outlined puffy clouds (figma .wx-cloud + ::before/::after bumps) -------------------- */
const CLOUD_TINTS = {
    day: ["#ffffff", "#d6ecfb"],
    rain: ["#b9c6d4", "#8ea0b3"],
    storm: ["#7f8ea3", "#5d6c82"],
    night: ["#3b5578", "#2b4262"],
};
function bumpPath(x, y, w, h, rx, ry) {
    return `M${x} ${y + h} V${y + ry} A${rx} ${ry} 0 0 1 ${x + rx} ${y} H${x + w - rx} A${rx} ${ry} 0 0 1 ${x + w} ${y + ry} V${y + h} Z`;
}
/* W = CSS width of the cloud body, s = CSS transform scale. Returns svg + body origin in px. */
function cloudSvg(W, s, fill, shade) {
    const minX = -1, minY = -24, maxX = Math.max(W, 81) + 1, maxY = 31;
    const vw = maxX - minX, vh = maxY - minY;
    const w = Math.ceil(vw * s), h = Math.ceil(vh * s);
    const b1 = { x: 15, y: -15, w: 34, h: 24 }, b2 = { x: 39, y: -23, w: 42, h: 31 };
    const bump = (b) => `<path d="${bumpPath(b.x, b.y, b.w, b.h, b.w / 2, b.h / 2)}" fill="${INK}"/>
<path d="${bumpPath(b.x + 3, b.y + 3, b.w - 6, b.h - 3, b.w / 2 - 3, b.h / 2 - 3)}" fill="${fill}"/>`;
    const svg = `${svgOpen(w, h, `${minX} ${minY} ${vw} ${vh}`, `preserveAspectRatio="none"`)}
<defs><clipPath id="pad"><rect x="3" y="3" width="${W - 6}" height="24" rx="12"/></clipPath></defs>
<rect x="0" y="0" width="${W}" height="30" rx="15" fill="${INK}"/>
<rect x="3" y="3" width="${W - 6}" height="24" rx="12" fill="${fill}"/>
<g clip-path="url(#pad)"><rect x="0" y="20" width="${W}" height="10" fill="${shade}"/></g>
${bump(b1)}${bump(b2)}</svg>`;
    return { svg, w, h, ox: Math.round(-minX * s), oy: Math.round(-minY * s) };
}
/* weather screen clouds c1, c2, c3 (figma: width 104 / 80 scale .7 / 70 scale .6) */
const CLOUDS = [["a", 104, 1], ["b", 80, 0.7], ["c", 70, 0.6]];
const cloudOrg = [];
for (const [id, W, s] of CLOUDS) {
    let geo;
    for (const [tint, [f, sh]] of Object.entries(CLOUD_TINTS)) {
        geo = cloudSvg(W, s, f, sh);
        add(`ui_wx_cloud_${id}_${tint}`, "RGB565A8", geo.w, geo.h, geo.svg);
    }
    cloudOrg.push([geo.ox, geo.oy]);
}

/* ---- chunky horizon waves: fill and outline as separate A8 masks ------------------------ */
const WAVE_BACK = "M0 18 Q20 6 40 18 T80 18 T120 18 T160 18 T200 18 T240 18 T280 18 T320 18 T360 18 T400 18 T440 18 T480 18 V40 H0Z";
const WAVE_FRONT = "M0 16 Q15 4 30 16 T60 16 T90 16 T120 16 T150 16 T180 16 T210 16 T240 16 T270 16 T300 16 T330 16 T360 16 T390 16 T420 16 T450 16 T480 16 V40 H0Z";
function waveSvg(d, part) {
    const paint = part === "fill" ? `fill="#fff"` : `fill="none" stroke="#fff" stroke-width="3"`;
    return `${svgOpen(528, 30, "0 0 480 40", `preserveAspectRatio="none"`)}<path d="${d}" ${paint}/></svg>`;
}
add("ui_wx_wave_back_fill", "A8", 528, 30, waveSvg(WAVE_BACK, "fill"));
add("ui_wx_wave_back_line", "A8", 528, 30, waveSvg(WAVE_BACK, "line"));
add("ui_wx_wave_front_fill", "A8", 528, 30, waveSvg(WAVE_FRONT, "fill"));
add("ui_wx_wave_front_line", "A8", 528, 30, waveSvg(WAVE_FRONT, "line"));

/* ---- rain and snow tiles (A8, tiled and scrolled at runtime) ----------------------------
   Rain falls 12 degrees off vertical (figma rotates the rain layer 12deg and scales it 1.25).
   Each tile is 64 px wide; one loop moves the offset by (-64, 300), a whole number of tiles in
   both axes, so the scroll wraps without a jump. */
const SLOPE = 64 / 300;
function rainTileSvg(w, h, streaks, sw) {
    const lines = [];
    for (const [x, y, len] of streaks) {
        for (const dx of [-w, 0, w]) for (const dy of [-h, 0, h]) {
            const x0 = x + dx, y0 = y + dy;
            lines.push(`<line x1="${x0}" y1="${y0}" x2="${(x0 - len * SLOPE).toFixed(2)}" y2="${y0 + len}"/>`);
        }
    }
    return `${svgOpen(w, h)}<g stroke="#fff" stroke-width="${sw}" stroke-linecap="butt">${lines.join("")}</g></svg>`;
}
add("ui_wx_rain_a", "A8", 64, 75, rainTileSvg(64, 75, [[10, 25, 17.5], [42, 60, 15]], 2.5));
add("ui_wx_rain_b", "A8", 64, 150, rainTileSvg(64, 150, [[20, 37, 25], [52, 112, 25]], 3.75));
const snowTile = (w, h, r) => `${svgOpen(w, h)}<circle cx="${w / 2}" cy="${h / 2}" r="${r}" fill="#fff"/></svg>`;
add("ui_wx_snow_a", "A8", 34, 30, snowTile(34, 30, 2.2));
add("ui_wx_snow_b", "A8", 46, 40, snowTile(46, 40, 2.2));

/* ---- the fox-figurehead caravel (same artwork as the Focus screen) ---------------------- */
const CARAVEL_INK = "#1b2a3a";
const CARAVEL = `<g stroke="${CARAVEL_INK}" stroke-width="3" stroke-linejoin="round" stroke-linecap="round">
<path d="M48 30 V92" fill="none" stroke-width="3.6"/>
<path d="M32 40 Q48 34 62 40 Q66 56 62 72 Q48 68 32 72 Q27 56 32 40 Z" fill="#fff1d6"/>
<path d="M48 37 Q56 37 62 40 Q66 56 62 72 Q56 70 48 70 Z" fill="#f2d9ad" stroke="none"/>
<path d="M32 40 Q48 34 62 40 Q66 56 62 72 Q48 68 32 72 Q27 56 32 40 Z" fill="none"/>
<path d="M33 56 Q48 52 63 56" fill="none" stroke="#e2574a" stroke-width="5"/>
<path d="M33 56 Q48 52 63 56" fill="none" stroke-width="1.4"/>
<path d="M86 8 V94" fill="none" stroke-width="4"/>
<path d="M75 20 H97 L94 30 H78 Z" fill="#c9884a"/>
<path d="M78 25 H94" fill="none" stroke-width="1.6"/>
<path d="M86 3 Q100 4 110 9 Q100 12 86 13 Z" fill="#fff4dc"/>
<path d="M93 4.4 V12 M101 6.4 V10.6" stroke="#e2574a" stroke-width="3"/>
<path d="M64 34 Q86 26 110 34 Q120 56 110 80 Q86 74 64 80 Q56 56 64 34 Z" fill="#ffd27a"/>
<path d="M76 31 Q80 56 76 78 L88 76 Q92 54 88 29 Z" fill="#f39a3d" stroke="none"/>
<path d="M98 30 Q104 54 100 77 L110 80 Q120 56 110 34 Z" fill="#f39a3d" stroke="none"/>
<path d="M64 34 Q86 26 110 34 Q120 56 110 80 Q86 74 64 80 Q56 56 64 34 Z" fill="none"/>
<path d="M70 40 Q74 52 70 64" fill="none" stroke="#fff8e6" stroke-width="3" opacity=".8"/>
<path d="M12 86 H128 Q138 86 140 78 L134 102 Q128 118 108 118 H38 Q20 118 14 104 Z" fill="#33b3aa"/>
<path d="M16 104 Q22 116 38 118 H108 Q128 118 134 102 L136 96 Q76 106 14 96 Z" fill="#1f8079" stroke="none"/>
<path d="M12 86 H128 Q138 86 140 78 L134 102 Q128 118 108 118 H38 Q20 118 14 104 Z" fill="none"/>
<path d="M14 92 H136" fill="none" stroke="#fff4dc" stroke-width="5"/>
<path d="M14 92 H136" fill="none" stroke-width="1.4"/>
<path d="M14 86 V78 H130 V86" fill="none" stroke-width="2.4"/>
<path d="M26 78 V86 M40 78 V86 M54 78 V86 M68 78 V86 M82 78 V86 M96 78 V86 M110 78 V86 M122 78 V86" stroke-width="2"/>
<path d="M22 99 Q60 104 128 99" fill="none" stroke="#7fe0d4" stroke-width="2.4" opacity=".7"/>
<circle cx="44" cy="106" r="4.4" fill="#fff4dc" stroke-width="2.4"/>
<circle cx="68" cy="107" r="4.4" fill="#fff4dc" stroke-width="2.4"/>
<circle cx="92" cy="107" r="4.4" fill="#fff4dc" stroke-width="2.4"/>
<circle cx="116" cy="105" r="4.4" fill="#fff4dc" stroke-width="2.4"/>
<path d="M14 78 V68" fill="none" stroke-width="2.2"/>
<rect x="9" y="58" width="10" height="11" rx="2" fill="#ffd27a" stroke-width="2.2"/>
<path d="M134 80 Q138 64 150 64 Q156 70 150 78 Q148 88 138 90 Z" fill="#f08a3c"/>
<path d="M139 67 L136 55 L145 63 Z" fill="#f08a3c"/>
<path d="M147 64 L149 54 L153 65 Z" fill="#f08a3c"/>
<path d="M142 77 Q148 82 154 72 Q150 70 146 74 Z" fill="#fff4dc" stroke-width="2"/>
<circle cx="145" cy="70" r="1.6" fill="${CARAVEL_INK}" stroke="none"/>
<circle cx="154.5" cy="71" r="1.6" fill="${CARAVEL_INK}" stroke="none"/>
<path d="M135 84 Q142 88 148 84 L146 92 L140 89 Z" fill="#e2574a" stroke-width="2"/>
</g>`;
add("ui_wx_ship", "RGB565A8", 96, 74, `${svgOpen(96, 74, "0 0 160 124")}${CARAVEL}</svg>`);

/* ---- barometer (figma WxBarometer): face, needle, and the hub + labels drawn over it ---- */
const ticks = [-70, -56, -42, -28, -14, 0, 14, 28, 42, 56, 70].map((a) =>
    `<line x1="75" y1="26" x2="75" y2="${a % 28 === 0 ? 33 : 30}" stroke="${INK}" stroke-width="${a % 28 === 0 ? 2.4 : 1.4}" stroke-linecap="round" transform="rotate(${a} 75 75)"/>`).join("");
const rivets = [[75, 14], [136, 75], [75, 136], [14, 75]].map(([x, y]) =>
    `<circle cx="${x}" cy="${y}" r="3" fill="#fff1c2" stroke="${INK}" stroke-width="1.5"/>`).join("");
add("ui_wx_baro_face", "RGB565A8", 150, 150, `${svgOpen(150, 150)}
<defs><radialGradient id="f" cx="45%" cy="38%" r="70%"><stop offset="0" stop-color="#fffbec"/><stop offset="1" stop-color="#efe0bb"/></radialGradient></defs>
<circle cx="78" cy="80" r="66" fill="${INK}"/>
<circle cx="75" cy="75" r="66" fill="#d9a54a" stroke="${INK}" stroke-width="4"/>
<circle cx="75" cy="75" r="58" fill="#f1cf7a" stroke="#a8782c" stroke-width="2"/>
<circle cx="75" cy="75" r="52" fill="url(#f)" stroke="${INK}" stroke-width="3"/>
${ticks}
<text x="75" y="104" text-anchor="middle" font-family="Fredoka" font-weight="700" font-size="8" fill="#a8543e" letter-spacing="1.5">BAROMETER</text>
${rivets}</svg>`);
/* needle drawn pointing up; image covers x 68..82, y 28..86 of the 150 box (pivot 7, 47) */
add("ui_wx_baro_needle", "RGB565A8", 14, 58, `${svgOpen(14, 58, "68 28 14 58")}
<path d="M75 30 L80 75 L75 84 L70 75 Z" fill="#183f52" stroke="${INK}" stroke-width="1.5" stroke-linejoin="round"/>
<path d="M75 30 L77.5 60 L72.5 60 Z" fill="#d65b42"/></svg>`);
const marks = [["STORM", -56], ["CHANGE", 0], ["FAIR", 56]].map(([m, a]) =>
    `<text x="75" y="45" text-anchor="middle" font-family="Fredoka" font-weight="700" font-size="9" fill="${a < 0 ? "#a8432f" : "#183f52"}" stroke="#fbf1d6" stroke-width="3" paint-order="stroke" stroke-linejoin="round" transform="rotate(${a} 75 75)">${m}</text>`).join("");
add("ui_wx_baro_over", "RGB565A8", 150, 90, `${svgOpen(150, 90)}
<circle cx="75" cy="75" r="7" fill="#f1cf7a" stroke="${INK}" stroke-width="3"/>${marks}</svg>`);

/* ---- big temperature glyphs: gradient fill, ink stroke, hard drop shadow ---------------- */
const TEMP_ADV = { "0": 36.16, "1": 24.26, "2": 36.22, "3": 36.16, "4": 35.26, "5": 31.55, "6": 33.34, "7": 33.41,
    "8": 34.62, "9": 33.34, "+": 31.36, "-": 25.79, "°": 24.26 };
const TEMP_H = 68, TEMP_BASE = 58, TEMP_ML = 3, TEMP_MR = 7;
const tempNames = { "+": "plus", "-": "minus", "°": "deg" };
const tempGlyphs = [];
for (const [ch, adv] of Object.entries(TEMP_ADV)) {
    const w = Math.ceil(adv) + TEMP_ML + TEMP_MR;
    const t = (paint) => `<text x="${TEMP_ML}" y="${TEMP_BASE}" font-family="Fredoka" font-weight="700" font-size="64" stroke-linejoin="round" ${paint}>${ch === "°" ? "&#176;" : ch}</text>`;
    const name = `ui_wx_temp_${tempNames[ch] ?? ch}`;
    add(name, "RGB565A8", w, TEMP_H, `${svgOpen(w, TEMP_H)}
<defs><linearGradient id="g" gradientUnits="userSpaceOnUse" x1="0" y1="${TEMP_BASE - 51}" x2="0" y2="${TEMP_BASE + 13}">
<stop offset="0" stop-color="#fff6d8"/><stop offset=".45" stop-color="#ffe08a"/><stop offset=".6" stop-color="#f3a83a"/><stop offset="1" stop-color="#e0782a"/></linearGradient></defs>
<g transform="translate(4 5)">${t(`fill="${INK}" stroke="${INK}" stroke-width="4"`)}</g>
${t(`fill="none" stroke="${INK}" stroke-width="4"`)}${t(`fill="url(#g)"`)}</svg>`);
    tempGlyphs.push({ ch, name, adv });
}
defines.push(`#define UI_WX_TEMP_MARGIN_L ${TEMP_ML}`, `#define UI_WX_TEMP_MARGIN_R ${TEMP_MR}`, `#define UI_WX_TEMP_BASELINE ${TEMP_BASE}`);

/* ---- forecast flags (parchment / today) and the rope they hang on ----------------------- */
function flagSvg(top, bottom) {
    const W = 57, H = 112;
    return `${svgOpen(W, H)}
<defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${top}"/><stop offset="1" stop-color="${bottom}"/></linearGradient>
<clipPath id="c"><polygon points="0,0 ${W},0 ${W},${H} ${W / 2},${H - 12} 0,${H}"/></clipPath></defs>
<g clip-path="url(#c)">
<path d="M0 6 A6 6 0 0 1 6 0 H${W - 6} A6 6 0 0 1 ${W} 6 V${H} H0 Z" fill="${INK}"/>
<path d="M2 6 A4 4 0 0 1 6 2 H${W - 6} A4 4 0 0 1 ${W - 2} 6 V${H - 2} H2 Z" fill="url(#g)"/>
</g>
<circle cx="${W / 2}" cy="6.5" r="3.5" fill="#c99a5a"/><circle cx="${W / 2}" cy="6.5" r="2.5" fill="none" stroke="#6b4426" stroke-width="2"/></svg>`;
}
add("ui_wx_flag", "RGB565A8", 57, 112, flagSvg("#fff9e6", "#eddbb6"));
add("ui_wx_flag_today", "RGB565A8", 57, 112, flagSvg("#fff1c4", "#ffd84a"));
add("ui_wx_rope", "RGB565A8", 436, 18, `${svgOpen(436, 18, "0 0 436 24", `preserveAspectRatio="none"`)}
<path d="M2 4 Q34 20 64 6 Q95 20 126 6 Q157 20 188 6 Q219 20 250 6 Q281 20 312 6 Q343 20 374 6 Q405 20 434 4" fill="none" stroke="${INK}" stroke-width="3.5" stroke-linecap="round" transform="translate(0 2)"/>
<path d="M2 4 Q34 20 64 6 Q95 20 126 6 Q157 20 188 6 Q219 20 250 6 Q281 20 312 6 Q343 20 374 6 Q405 20 434 4" fill="none" stroke="#d9a96a" stroke-width="3.5" stroke-linecap="round"/></svg>`);

/* ---- small ship's helm inside a title ribbon (figma Helm) ------------------------------- */
function helmSvg(px) {
    const spokes = (c, w, r) => Array.from({ length: 8 }, (_, i) => {
        const a = (i * Math.PI) / 4, x = (Math.cos(a) * 8.6).toFixed(2), y = (Math.sin(a) * 8.6).toFixed(2);
        return `<line x1="0" y1="0" x2="${x}" y2="${y}" stroke="${c}" stroke-width="${w}" stroke-linecap="round"/><circle cx="${x}" cy="${y}" r="${r}" fill="${c}"/>`;
    }).join("");
    return `${svgOpen(px, px, "-12 -12 24 24")}
<circle r="5.4" fill="none" stroke="${INK}" stroke-width="3.4"/>${spokes(INK, 3.2, 2.6)}<circle r="3.2" fill="${INK}"/>
<circle r="5.4" fill="none" stroke="#c98b4e" stroke-width="1.6"/>${spokes("#c98b4e", 1.4, 1.5)}<circle r="2" fill="#e2b552"/></svg>`;
}
add("ui_wx_helm", "RGB565A8", 19, 19, helmSvg(19));

/* ---- title ribbon tails for a 33 px ribbon (figma .title-bar h1::before/::after) ------- */
function tailSvg(left) {
    const pts = left ? "1,1 20,1 20,32 1,32 8,16.5" : "1,1 20,1 13,16.5 20,32 1,32";
    return `${svgOpen(21, 33)}<polygon points="${pts}" fill="#e2cd9e"/>
<path d="M1 1 H20 M1 32 H20" stroke="#ae8551" stroke-width="2"/></svg>`;
}
add("ui_wx_tail_l", "RGB565A8", 21, 33, tailSvg(true));
add("ui_wx_tail_r", "RGB565A8", 21, 33, tailSvg(false));

/* ---- City screen art -------------------------------------------------------------------- */
add("ui_wx_city_anchor", "RGB565A8", 31, 31, `${svgOpen(31, 31, "0 0 31 31")}
<circle cx="15.5" cy="15.5" r="15.5" fill="${INK}"/><circle cx="15.5" cy="15.5" r="13.5" fill="#1b5d78"/>
<g transform="translate(4 4) scale(.958)" fill="none" stroke="#ffe6a3" stroke-width="2.4" stroke-linecap="round">
<circle cx="12" cy="5" r="2.4"/><path d="M12 7.4 V20 M7 11 H17 M4.5 14.5 C5 18.5 8 20.5 12 20.5 S19 18.5 19.5 14.5"/></g></svg>`);
add("ui_wx_city_spyglass", "RGB565A8", 22, 22, `${svgOpen(22, 22, "0 0 24 24")}
<g fill="#e2b552" stroke="${INK}" stroke-width="2.2" stroke-linejoin="round" stroke-linecap="round">
<path d="M3.5 16.5 L13 7"/><path d="M12 6 L15 3 L21 9 L18 12 Z"/></g></svg>`);
add("ui_wx_city_pin", "RGB565A8", 26, 26, `${svgOpen(26, 26, "0 0 24 24")}
<path d="M12 22 C 7 15 5 12 5 9 A 7 7 0 0 1 19 9 C 19 12 17 15 12 22 Z" fill="#d65b42" stroke="${INK}" stroke-width="2"/>
<circle cx="12" cy="9" r="2.6" fill="#fff6e0" stroke="${INK}" stroke-width="2"/></svg>`);
add("ui_wx_city_compass", "RGB565A8", 46, 46, `${svgOpen(46, 46, "0 0 60 60")}
<circle cx="30" cy="30" r="22" fill="#fff3cf" stroke="${INK}" stroke-width="3"/>
<path d="M30 6 L35 30 L30 54 L25 30 Z" fill="#d65b42" stroke="${INK}" stroke-width="2" stroke-linejoin="round"/>
<path d="M6 30 L30 25 L54 30 L30 35 Z" fill="#1b5d78" stroke="${INK}" stroke-width="2" stroke-linejoin="round"/>
<circle cx="30" cy="30" r="4" fill="#e2b552" stroke="${INK}" stroke-width="2"/></svg>`);
/* opaque sea strip at the bottom of the City screen, on the flat sky colour behind it */
add("ui_wx_city_sea", "RGB565", 480, 78, `${svgOpen(480, 78, "0 0 480 90", `preserveAspectRatio="none"`)}
<rect width="480" height="90" fill="#cfeefa"/>
<path d="M0 26 Q 30 12 60 26 T 120 26 T 180 26 T 240 26 T 300 26 T 360 26 T 420 26 T 480 26 V 90 H 0 Z" fill="#2a8fc0" stroke="${INK}" stroke-width="3"/>
<path d="M0 50 Q 40 36 80 50 T 160 50 T 240 50 T 320 50 T 400 50 T 480 50 V 90 H 0 Z" fill="#1c6f9b" stroke="${INK}" stroke-width="3"/></svg>`);

/* ---- C emission ------------------------------------------------------------------------- */
function dump(buf) {
    const out = [];
    for (let i = 0; i < buf.length; i += 16) {
        out.push("    " + [...buf.subarray(i, i + 16)].map((b) => `0x${b.toString(16).padStart(2, "0")}`).join(",") + ",");
    }
    return out.join("\n");
}
const h = `#ifndef UI_WEATHER_ART_H
#define UI_WEATHER_ART_H

#include "lvgl.h"

/* Generated by tools/weather_art/generate.mjs - do not edit. */
${items.map((i) => `extern const lv_image_dsc_t ${i.name};`).join("\n")}

/* Cloud art: [shape a/b/c][tint day/rain/storm/night]; org = where the cloud body's top-left
   corner (the figma .wx-cloud box) sits inside the image. */
#define UI_WX_CLOUD_DAY 0
#define UI_WX_CLOUD_RAIN 1
#define UI_WX_CLOUD_STORM 2
#define UI_WX_CLOUD_NIGHT 3
extern const lv_image_dsc_t *const ui_wx_clouds[3][4];
extern const int16_t ui_wx_cloud_org[3][2];

/* Big temperature glyphs: one image per character; glyphs overlap by
   UI_WX_TEMP_MARGIN_L + UI_WX_TEMP_MARGIN_R so the advance is the font's. */
${defines.join("\n")}
const lv_image_dsc_t *ui_wx_temp_glyph(char ch);
int32_t ui_wx_temp_advance(char ch);

#endif
`;
const c = [`#include "ui_weather_art.h"`, ``, `/* Generated by tools/weather_art/generate.mjs - do not edit. */`, ``];
for (const i of items) {
    c.push(`static const LV_ATTRIBUTE_MEM_ALIGN uint8_t ${i.name}_map[] = {`, dump(i.data), `};`, ``);
    c.push(`const lv_image_dsc_t ${i.name} = {`,
        `    .header.magic = LV_IMAGE_HEADER_MAGIC,`,
        `    .header.cf = LV_COLOR_FORMAT_${i.cf},`,
        `    .header.flags = 0,`,
        `    .header.w = ${i.w},`,
        `    .header.h = ${i.h},`,
        `    .header.stride = ${i.stride},`,
        `    .header.reserved_2 = 0,`,
        `    .data_size = sizeof(${i.name}_map),`,
        `    .data = ${i.name}_map,`,
        `};`, ``);
}
const tints = Object.keys(CLOUD_TINTS);
c.push(`const lv_image_dsc_t *const ui_wx_clouds[3][4] = {`,
    CLOUDS.map(([id]) => `    { ${tints.map((t) => `&ui_wx_cloud_${id}_${t}`).join(", ")} },`).join("\n"), `};`, ``);
c.push(`const int16_t ui_wx_cloud_org[3][2] = {`, cloudOrg.map(([x, y]) => `    { ${x}, ${y} },`).join("\n"), `};`, ``);
c.push(`const lv_image_dsc_t *ui_wx_temp_glyph(char ch)`, `{`, `    switch (ch) {`,
    ...tempGlyphs.map((g) => `    case ${g.ch === "°" ? "'\\xB0'" : `'${g.ch}'`}: return &${g.name};`),
    `    default: return NULL;`, `    }`, `}`, ``);
c.push(`int32_t ui_wx_temp_advance(char ch)`, `{`, `    switch (ch) {`,
    ...tempGlyphs.map((g) => `    case ${g.ch === "°" ? "'\\xB0'" : `'${g.ch}'`}: return ${Math.round(g.adv)};`),
    `    default: return 0;`, `    }`, `}`, ``);
writeFileSync(OUT_H, h);
writeFileSync(OUT_C, c.join("\n"));
const bytes = items.reduce((t, i) => t + i.data.length, 0);
console.log(`wrote ${items.length} images, ${(bytes / 1024).toFixed(0)} KB of pixel data`);
for (const i of items) console.log(`  ${i.name} ${i.cf} ${i.w}x${i.h} ${(i.data.length / 1024).toFixed(1)} KB`);
