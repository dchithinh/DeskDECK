/* Focus voyage artwork for firmware (original designs, mirrors figma/src/App.tsx Focus screens).
   Writes components/ui/src/ui_focus_art.{c,h}.
   Run: cd tools/focus_art && npm i @resvg/resvg-js && node generate.mjs
   A8 images are recoloured at runtime (like ui_icons); ARGB8888 images carry their own colour;
   the full-screen chart background is RGB565 (opaque, 480x480) to save flash. */
import { writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { Resvg } from "@resvg/resvg-js";

const HERE = dirname(fileURLToPath(import.meta.url));
const ROOT = join(HERE, "..", "..");
const FONT = join(ROOT, "tools", "figma_fonts", "Fredoka-Bold.ttf");
const OUT_H = join(ROOT, "components", "ui", "src", "ui_focus_art.h");
const OUT_C = join(ROOT, "components", "ui", "src", "ui_focus_art.c");
const INK = "#1b2a3a";

function render(svg, w, h) {
    const r = new Resvg(svg, {
        fitTo: { mode: "width", value: w },
        background: "rgba(0,0,0,0)",
        font: { fontFiles: [FONT], loadSystemFonts: false, defaultFontFamily: "Fredoka" },
    }).render();
    if (r.width !== w || r.height !== h) throw new Error(`size ${r.width}x${r.height} != ${w}x${h}`);
    return r.pixels;
}

/* ---- original line icons (24 grid, 2px stroke) ------------------------------------------- */
const anchor = `<circle cx="12" cy="5" r="1.8"/><path d="M12 7v12M8.5 10h7M5 14.5c.6 3 3.4 4.8 7 4.8s6.4-1.8 7-4.8M5 14.5l-1.5 1.5M5 14.5l1.8.9M19 14.5l1.5 1.5M19 14.5l-1.8.9"/>`;
const GLYPHS = {
    sail: `<path d="M12 3v14"/><path d="M11 4.5 5 15h6Z" fill="white" fill-opacity=".25"/><path d="M13 6.5 18 15h-5Z" fill="white" fill-opacity=".25"/><path d="M3.5 17.5h17l-2.5 3H6Z"/>`,
    anchor_down: anchor,
    anchor_up: `<g transform="translate(-2.5 1.5) scale(.82)">${anchor}</g><path d="M19 12V4M16.2 6.8 19 4l2.8 2.8"/>`,
    again: `<path d="M19.5 12a7.5 7.5 0 1 1-2.2-5.3"/><path d="M17.6 2.8v4.1h-4.1"/><path d="M9.6 12.9 12 8.8v6.4M14.6 13.6H9.4"/>`,
    anchor: `<circle cx="12" cy="5" r="2"/><path d="M12 7v13M8 10h8M5 14c0 4 3 6 7 6s7-2 7-6"/>`,
    boat: `<path d="M12 3v12M12 4 5 14h7M13 6l5 8h-5M4 16h16l-3 4H7Z"/>`,
};
function glyphSvg(inner) {
    return `<svg xmlns="http://www.w3.org/2000/svg" width="60" height="60" viewBox="0 0 24 24" fill="none" stroke="white" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">${inner}</svg>`;
}

/* ---- sloop used on the dial, chart and plan strip --------------------------------------- */
function sloopSvg(size, lantern = false) {
    return `<svg xmlns="http://www.w3.org/2000/svg" width="${size}" height="${size}" viewBox="0 0 40 40">
<g stroke-linejoin="round">
<path d="M21 6 L21 27 L9 27 Z" fill="#fff6df" stroke="#183f52" stroke-width="1.4"/>
<path d="M23 10 L23 27 L31 27 Z" fill="#f3e2bd" stroke="#183f52" stroke-width="1.4"/>
<path d="M22 4 V29" stroke="#6b4426" stroke-width="2"/>
<path d="M22 4 L28 5.5 L22 7 Z" fill="#d65b42"/>
<path d="M5 29 H35 L31 35 H10 Z" fill="#8a5532" stroke="#4e2e17" stroke-width="1.4"/>
${lantern ? `<circle cx="33" cy="27" r="1.6" fill="#ffd27a"/>` : ""}
</g></svg>`;
}

/* ---- the fox-figurehead caravel (original) ---------------------------------------------- */
const CARAVEL = `<g stroke="${INK}" stroke-width="3" stroke-linejoin="round" stroke-linecap="round">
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
<circle cx="145" cy="70" r="1.6" fill="${INK}" stroke="none"/>
<circle cx="154.5" cy="71" r="1.6" fill="${INK}" stroke="none"/>
<path d="M135 84 Q142 88 148 84 L146 92 L140 89 Z" fill="#e2574a" stroke-width="2"/>
</g>`;
function caravelSvg(w) {
    return `<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${Math.round((w * 124) / 160)}" viewBox="0 0 160 124">${CARAVEL}</svg>`;
}

/* ---- treasure chest (Logbook) and goal badge -------------------------------------------- */
function chestSvg(open) {
    const coins = [];
    for (let i = 0; i < 9; i++) {
        const cx = 22 + (i % 5) * 13 + (i >= 5 ? 6 : 0);
        const cy = i >= 5 ? 31 : 37;
        coins.push(`<ellipse cx="${cx}" cy="${cy}" rx="6.5" ry="3.6" fill="#f4c95c" stroke="#b9862c" stroke-width="1.2"/>`);
    }
    const lid = `<path d="M10 38 V28 Q48 8 86 28 V38 Z" fill="#9a5f36" stroke="#4a2a14" stroke-width="2.5" stroke-linejoin="round"/>
<path d="M29 19 V38 M67 19 V38" stroke="#c99642" stroke-width="5"/>`;
    return `<svg xmlns="http://www.w3.org/2000/svg" width="96" height="84" viewBox="0 -4 96 84">
<ellipse cx="48" cy="75" rx="40" ry="4" fill="rgba(90,60,25,.18)"/>
<rect x="10" y="38" width="76" height="34" rx="5" fill="#7a4a2b" stroke="#4a2a14" stroke-width="2.5"/>
${open ? coins.join("") : ""}
<path d="M29 38 V72 M67 38 V72" stroke="#c99642" stroke-width="5"/>
${open ? `<g transform="rotate(16 86 38) translate(2 -6)">${lid}</g>` : lid}
<rect x="42" y="34" width="12" height="13" rx="2" fill="#f1cf7a" stroke="#6b4426" stroke-width="2"/>
</svg>`;
}
function goalBadgeSvg(size) {
    return `<svg xmlns="http://www.w3.org/2000/svg" width="${size}" height="${size}" viewBox="0 0 30 30">
<defs><radialGradient id="g" cx="40%" cy="35%" r="70%"><stop offset="0" stop-color="#ffe7a0"/><stop offset="1" stop-color="#e9b94e"/></radialGradient></defs>
<circle cx="15" cy="15" r="13.5" fill="url(#g)" stroke="#a8782c" stroke-width="2"/>
<g transform="translate(6 7) scale(.75)">
<path d="M3 9 Q12 1 21 9 V18 H3 Z" fill="#8a5532" stroke="#4a2a14" stroke-width="1.4" stroke-linejoin="round"/>
<path d="M3 9 H21 M9 5 V18 M15 5 V18" fill="none" stroke="#c99642" stroke-width="1.4"/>
<rect x="10.5" y="8" width="3" height="4" rx=".6" fill="#fff1c2" stroke="#4a2a14" stroke-width=".8"/>
</g></svg>`;
}

/* ---- title ribbon tails ----------------------------------------------------------------- */
function tailSvg(left) {
    const pts = left ? "1,1 20,1 20,29 1,29 8,15" : "1,1 20,1 13,15 20,29 1,29";
    return `<svg xmlns="http://www.w3.org/2000/svg" width="21" height="30" viewBox="0 0 21 30">
<polygon points="${pts}" fill="#e2cd9e"/>
<path d="${left ? "M1 1 H20 M1 29 H20" : "M1 1 H20 M1 29 H20"}" stroke="#ae8551" stroke-width="2"/></svg>`;
}

/* ---- full-screen chart background (stops match figma CHART_STOPS) ----------------------- */
const STOPS = [
    { x: 58, y: 412, name: "Port" },
    { x: 158, y: 336, name: "Lantern Isle" },
    { x: 288, y: 382, name: "Teacup Rock" },
    { x: 366, y: 282, name: "Whistle Key" },
    { x: 300, y: 206, name: "Home Harbour" },
];
const CTRL = [{ x: 84, y: 344 }, { x: 226, y: 322 }, { x: 362, y: 360 }, { x: 380, y: 216 }];
function pt(leg, t) {
    const a = STOPS[leg], c = CTRL[leg], b = STOPS[leg + 1], u = 1 - t;
    return [u * u * a.x + 2 * u * t * c.x + t * t * b.x, u * u * a.y + 2 * u * t * c.y + t * t * b.y];
}
function island(x, y, s, palm) {
    return `<g transform="translate(${x} ${y}) scale(${s})">
<path d="M-34 6 Q-30 -10 -10 -14 Q8 -22 24 -12 Q38 -6 34 8 Q20 16 0 14 Q-24 18 -34 6 Z" fill="#a8d3c8" stroke="#2c4a5a" stroke-width="2.4"/>
<path d="M-26 4 Q-22 -6 -8 -9 Q8 -15 20 -7 Q28 -2 25 6 Q12 11 -2 9 Q-18 12 -26 4 Z" fill="#d9b46a" stroke="#6b4426" stroke-width="2"/>
${palm ? `<g fill="none" stroke="#3e6b3a" stroke-width="3" stroke-linecap="round"><path d="M2 -6 Q4 -20 0 -30"/><path d="M0 -30 Q-10 -34 -16 -28 M0 -30 Q10 -36 16 -29 M0 -30 Q-4 -40 -12 -40 M0 -30 Q6 -40 13 -40"/></g>` : ""}
</g>`;
}
function chartSvg() {
    const grid = [80, 160, 240, 320, 400].map((v) => `<path d="M${v} 0 V480 M0 ${v} H480"/>`).join("");
    const waves = [[40, 220], [110, 250], [210, 230], [430, 300], [250, 420], [380, 420], [130, 450], [450, 190], [30, 300]]
        .map(([x, y]) => `<path d="M${x} ${y} q6 -6 12 0 t12 0"/>`).join("");
    const route = [0, 1, 2, 3].map((i) => {
        const p = Array.from({ length: 25 }, (_, k) => pt(i, k / 24));
        return `<path d="M${p.map(([x, y]) => `${x.toFixed(1)} ${y.toFixed(1)}`).join(" L")}"/>`;
    }).join("");
    const labels = STOPS.map((s, i) => {
        const x = s.x + (i === 4 ? -58 : 0);
        const y = s.y + (i === 0 ? 24 : i === 4 ? 4 : 28);
        return `<text x="${x}" y="${y}" text-anchor="middle" font-family="Fredoka" font-weight="700" font-size="12" fill="#4a2a14" stroke="#f6e6be" stroke-width="4" paint-order="stroke">${s.name}</text>`;
    }).join("");
    return `<svg xmlns="http://www.w3.org/2000/svg" width="480" height="480" viewBox="0 0 480 480">
<defs><radialGradient id="paper" cx="50%" cy="45%" r="75%"><stop offset="0" stop-color="#fbefcf"/><stop offset=".7" stop-color="#efd9a6"/><stop offset="1" stop-color="#c99a5a"/></radialGradient>
<linearGradient id="scroll" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff6dc"/><stop offset="1" stop-color="#ecd3a0"/></linearGradient>
<linearGradient id="rod" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#d9b47a"/><stop offset=".5" stop-color="#f5dfb0"/><stop offset="1" stop-color="#c99a5a"/></linearGradient></defs>
<rect width="480" height="480" fill="url(#paper)"/>
<g stroke="rgba(120,80,40,.12)" stroke-width="1">${grid}</g>
<g fill="none" stroke="rgba(40,90,110,.45)" stroke-width="2" stroke-linecap="round">${waves}</g>
<g transform="translate(28 214)" fill="none" stroke="#2c4a5a" stroke-width="3.5" stroke-linecap="round">
<path d="M0 20 q10 -24 20 0 q10 24 20 0 q10 -24 20 0"/><path d="M60 20 q8 -20 18 -14 q8 6 0 14"/>
<circle cx="72" cy="8" r="1.8" fill="#2c4a5a" stroke="none"/><path d="M-6 26 q12 6 24 0 M34 26 q12 6 24 0" stroke-width="2" opacity=".6"/></g>
<g transform="translate(420 412)"><circle r="34" fill="rgba(255,248,225,.6)" stroke="#6b4426" stroke-width="2"/>
<circle r="26" fill="none" stroke="#6b4426" stroke-width="2" stroke-dasharray="3 4"/>
<path d="M0 -40 L6 -6 L0 0 L-6 -6 Z" fill="#d65b42" stroke="#1b2a3a"/><path d="M0 40 L6 6 L0 0 L-6 6 Z" fill="#2c4a5a" stroke="#1b2a3a"/>
<path d="M-40 0 L-6 -6 L0 0 L-6 6 Z" fill="#2c4a5a" stroke="#1b2a3a"/><path d="M40 0 L6 -6 L0 0 L6 6 Z" fill="#2c4a5a" stroke="#1b2a3a"/>
<text y="-44" text-anchor="middle" font-family="Fredoka" font-weight="700" font-size="12" fill="#6b2a1a">N</text></g>
${island(158, 336, 0.95, true)}${island(288, 382, 0.8, false)}${island(366, 282, 0.9, true)}
<g transform="translate(58 412)" fill="#e8cfa0" stroke="#4a2a14" stroke-width="2.2" stroke-linejoin="round">
<path d="M-18 10 H18 V2 H-18 Z"/><path d="M-12 2 V-14 L0 -22 L12 -14 V2"/><path d="M-4 2 V-6 H4 V2"/></g>
<g transform="translate(300 206)" stroke="#4a2a14" stroke-width="2.2" stroke-linejoin="round">
<path d="M-10 14 H10 L6 -18 H-6 Z" fill="#e8cfa0"/><path d="M-8 -18 H8 L0 -28 Z" fill="#d65b42"/><circle cy="-23" r="3" fill="#ffd27a" stroke="none"/></g>
<g fill="none" stroke="#6b4426" stroke-width="3" stroke-dasharray="2 9" stroke-linecap="round" opacity=".75">${route}</g>
${labels}
<text x="320" y="214" font-family="Fredoka" font-weight="700" font-size="26" fill="#c8442f">X</text>
<g transform="translate(91 18)">
<rect x="9" y="3" width="282" height="102" rx="6" fill="#4a2a14" opacity=".55" transform="translate(4 4)"/>
<rect x="9" y="3" width="282" height="102" rx="6" fill="url(#scroll)" stroke="#4a2a14" stroke-width="3"/>
<rect x="-3" y="-3" width="16" height="114" rx="8" fill="url(#rod)" stroke="#4a2a14" stroke-width="3"/>
<rect x="287" y="-3" width="16" height="114" rx="8" fill="url(#rod)" stroke="#4a2a14" stroke-width="3"/>
</g>
<path transform="translate(380 26)" d="M8 0 L9.9 6.1 L16 8 L9.9 9.9 L8 16 L6.1 9.9 L0 8 L6.1 6.1 Z" fill="#fff6d8"/>
</svg>`;
}

/* ---- big chart-timer digits (0-9) -------------------------------------------------------- */
function digitSvg(ch, w, h) {
    return `<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="0 0 ${w} ${h}">
<defs><linearGradient id="d" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff6d8"/><stop offset=".45" stop-color="#ffe08a"/><stop offset=".6" stop-color="#f3a83a"/><stop offset="1" stop-color="#e0782a"/></linearGradient></defs>
<text x="${w / 2 - 2}" y="${h - 14}" text-anchor="middle" font-family="Fredoka" font-weight="700" font-size="92" fill="#2b1608" stroke="#2b1608" stroke-width="8" stroke-linejoin="round" transform="translate(4 5)">${ch}</text>
<text x="${w / 2 - 2}" y="${h - 14}" text-anchor="middle" font-family="Fredoka" font-weight="700" font-size="92" fill="url(#d)" stroke="#2b1608" stroke-width="8" stroke-linejoin="round" paint-order="stroke">${ch}</text>
</svg>`;
}

/* ---- C emission ------------------------------------------------------------------------- */
function dump(buf) {
    const out = [];
    for (let i = 0; i < buf.length; i += 16) {
        out.push("    " + [...buf.subarray(i, i + 16)].map((b) => `0x${b.toString(16).padStart(2, "0")}`).join(",") + ",");
    }
    return out.join("\n");
}
function toA8(rgba) { const o = Buffer.alloc(rgba.length / 4); for (let i = 0; i < o.length; i++) o[i] = rgba[i * 4 + 3]; return o; }
function toARGB(rgba) { const o = Buffer.alloc(rgba.length); for (let i = 0; i < rgba.length; i += 4) { const a = rgba[i + 3];
    /* resvg gives premultiplied RGBA; LVGL ARGB8888 expects straight BGRA */
    const un = (c) => (a ? Math.min(255, Math.round((c * 255) / a)) : 0);
    o[i] = un(rgba[i + 2]); o[i + 1] = un(rgba[i + 1]); o[i + 2] = un(rgba[i]); o[i + 3] = a; } return o; }
function toRGB565A8(rgba) { const n = rgba.length / 4; const o = Buffer.alloc(n * 3);
    for (let i = 0; i < n; i++) { const a = rgba[i * 4 + 3]; const un = (c) => (a ? Math.min(255, Math.round((c * 255) / a)) : 0);
        const r = un(rgba[i * 4]), g = un(rgba[i * 4 + 1]), b = un(rgba[i * 4 + 2]);
        const v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3); o[i * 2] = v & 0xff; o[i * 2 + 1] = v >> 8; o[n * 2 + i] = a; }
    return o; }
function toRGB565(rgba) { const o = Buffer.alloc((rgba.length / 4) * 2); for (let i = 0, j = 0; i < rgba.length; i += 4, j += 2) {
    const v = ((rgba[i] >> 3) << 11) | ((rgba[i + 1] >> 2) << 5) | (rgba[i + 2] >> 3); o[j] = v & 0xff; o[j + 1] = v >> 8; } return o; }

const items = [];
const PREVIEW = process.env.FOCUS_ART_PREVIEW;
import { mkdirSync } from "node:fs";
function preview(name, svg, w, h) {
    if (!PREVIEW) return;
    mkdirSync(PREVIEW, { recursive: true });
    const r = new Resvg(svg, { fitTo: { mode: "width", value: w * 2 }, background: "rgba(0,0,0,0)",
        font: { fontFiles: [FONT], loadSystemFonts: false, defaultFontFamily: "Fredoka" } }).render();
    writeFileSync(join(PREVIEW, name + ".png"), r.asPng());
}
function add(name, cf, w, h, data, bpp) { items.push({ name, cf, w, h, data, stride: w * bpp }); }

for (const [n, svg] of Object.entries(GLYPHS)) add(`ui_focus_ico_${n}`, "A8", 60, 60, toA8(render(glyphSvg(svg), 60, 60)), 1);
add("ui_focus_sloop_34", "ARGB8888", 34, 34, toARGB(render(sloopSvg(34), 34, 34)), 4);
add("ui_focus_sloop_30", "ARGB8888", 30, 30, toARGB(render(sloopSvg(30), 30, 30)), 4);
add("ui_focus_sloop_22", "ARGB8888", 22, 22, toARGB(render(sloopSvg(22), 22, 22)), 4);
add("ui_focus_caravel", "ARGB8888", 84, 65, toARGB(render(caravelSvg(84), 84, 65)), 4);
add("ui_focus_chest", "ARGB8888", 96, 84, toARGB(render(chestSvg(false), 96, 84)), 4);
add("ui_focus_chest_open", "ARGB8888", 96, 84, toARGB(render(chestSvg(true), 96, 84)), 4);
add("ui_focus_goal_badge", "ARGB8888", 30, 30, toARGB(render(goalBadgeSvg(30), 30, 30)), 4);
add("ui_focus_ribbon_l", "ARGB8888", 21, 30, toARGB(render(tailSvg(true), 21, 30)), 4);
add("ui_focus_ribbon_r", "ARGB8888", 21, 30, toARGB(render(tailSvg(false), 21, 30)), 4);
preview("chart", chartSvg(), 480, 480); preview("caravel", caravelSvg(84), 84, 65); preview("chest_open", chestSvg(true), 96, 84);
preview("chest", chestSvg(false), 96, 84); preview("digit5", digitSvg("5", 64, 104), 64, 104); preview("tail_l", tailSvg(true), 21, 30);
preview("badge", goalBadgeSvg(30), 30, 30); preview("sloop", sloopSvg(34), 34, 34);
add("ui_focus_chart_bg", "RGB565", 480, 480, toRGB565(render(chartSvg(), 480, 480)), 2);
for (let d = 0; d <= 9; d++) add(`ui_focus_digit_${d}`, "RGB565A8", 64, 104, toRGB565A8(render(digitSvg(String(d), 64, 104), 64, 104)), 2);

const h = `#ifndef UI_FOCUS_ART_H
#define UI_FOCUS_ART_H

#include "lvgl.h"

/* Generated by tools/focus_art/generate.mjs - do not edit. */
${items.map((i) => `extern const lv_image_dsc_t ${i.name};`).join("\n")}

extern const lv_image_dsc_t *const ui_focus_digits[10];

/* Full-screen chart stops and route control points (figma CHART_STOPS / CHART_CTRL). */
#define UI_FOCUS_CHART_STOPS 5
extern const int16_t ui_focus_chart_stop_xy[UI_FOCUS_CHART_STOPS][2];
extern const int16_t ui_focus_chart_ctrl_xy[UI_FOCUS_CHART_STOPS - 1][2];
extern const char *const ui_focus_chart_stop_name[UI_FOCUS_CHART_STOPS];

#endif
`;
const c = [`#include "ui_focus_art.h"`, ``, `/* Generated by tools/focus_art/generate.mjs - do not edit. */`, ``];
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
c.push(`const lv_image_dsc_t *const ui_focus_digits[10] = {`,
    `    ${[...Array(10).keys()].map((d) => `&ui_focus_digit_${d}`).join(", ")},`, `};`, ``);
c.push(`const int16_t ui_focus_chart_stop_xy[UI_FOCUS_CHART_STOPS][2] = {`,
    STOPS.map((s) => `    { ${s.x}, ${s.y} },`).join("\n"), `};`, ``);
c.push(`const int16_t ui_focus_chart_ctrl_xy[UI_FOCUS_CHART_STOPS - 1][2] = {`,
    CTRL.map((s) => `    { ${s.x}, ${s.y} },`).join("\n"), `};`, ``);
c.push(`const char *const ui_focus_chart_stop_name[UI_FOCUS_CHART_STOPS] = {`,
    STOPS.map((s) => `    "${s.name}",`).join("\n"), `};`, ``);
writeFileSync(OUT_H, h);
writeFileSync(OUT_C, c.join("\n"));
const bytes = items.reduce((t, i) => t + i.data.length, 0);
console.log(`wrote ${items.length} images, ${(bytes / 1024).toFixed(0)} KB of pixel data`);
