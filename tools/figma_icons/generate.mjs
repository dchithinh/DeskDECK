import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { Resvg } from "@resvg/resvg-js";

const SIZE = 60;
const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const OUT_H = join(ROOT, "components", "ui", "src", "ui_icons.h");
const OUT_C = join(ROOT, "components", "ui", "src", "ui_icons.c");

const ICONS = {
    arrow: `<path d="M5 12h14"/><path d="m15 8 4 4-4 4"/>`,
    back: `<path d="m15 18-6-6 6-6"/>`,
    bulb: `<path d="M9 18h6"/><path d="M10 22h4"/><path d="M8.5 14.5A6 6 0 1 1 15.5 14.5C14.6 15.2 14 16.1 14 17h-4c0-.9-.6-1.8-1.5-2.5Z"/>`,
    camera: `<path d="M4 8h4l2-2h4l2 2h4v11H4Z"/><circle cx="12" cy="13.5" r="3.5"/>`,
    check: `<path d="m5 12 4 4L19 6"/>`,
    chevron: `<path d="m9 18 6-6-6-6"/>`,
    clock: `<circle cx="12" cy="12" r="8"/><path d="M12 8v4l3 2"/>`,
    cloud: `<path d="M7 18h10a4 4 0 0 0 .4-8 6 6 0 0 0-11.4 2A3.5 3.5 0 0 0 7 18Z"/>`,
    droplet: `<path d="M12 3s6 7 6 11a6 6 0 1 1-12 0c0-4 6-11 6-11Z"/>`,
    fan: `<circle cx="12" cy="12" r="2"/><path d="M12 10c-1-4 1-7 4-6 2 1 1 5-2 7M14 13c4 1 5 5 2 7-2 1-5-2-4-6M10 13c-3 3-7 2-7-1 0-3 4-4 7-1"/>`,
    focus: `<path d="M8 3H5a2 2 0 0 0-2 2v3M16 3h3a2 2 0 0 1 2 2v3M8 21H5a2 2 0 0 1-2-2v-3M16 21h3a2 2 0 0 0 2-2v-3"/><circle cx="12" cy="12" r="3"/>`,
    home: `<path d="m3 11 9-8 9 8"/><path d="M5 10v10h14V10M9 20v-6h6v6"/>`,
    info: `<circle cx="12" cy="12" r="9"/><path d="M12 16v-4"/><circle cx="12" cy="8" r=".8" fill="white" stroke="none"/>`,
    minus: `<path d="M5 12h14"/>`,
    moon: `<path d="M18.5 14.6A7.2 7.2 0 1 1 9.4 5.4 5.8 5.8 0 0 0 18.5 14.6Z"/><path d="M17 4l.7 1.8 1.8.7-1.8.7-.7 1.8-.7-1.8-1.8-.7 1.8-.7Z" fill="white" stroke="none"/>`,
    music: `<path d="M9 18V6l10-2v12"/><circle cx="6" cy="18" r="3"/><circle cx="16" cy="16" r="3"/>`,
    pause: `<path d="M9 7v10M15 7v10"/>`,
    play: `<path d="m9 7 8 5-8 5Z"/>`,
    plus: `<path d="M12 5v14M5 12h14"/>`,
    rain: `<path d="M7 15h10a4 4 0 0 0 .4-8 6 6 0 0 0-11.4 2A3.5 3.5 0 0 0 7 15Z"/><path d="M8 18v2M12 17v3M16 18v2"/>`,
    settings: `<circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.7 1.7 0 0 0 .3 1.9l.1.1-2.8 2.8-.1-.1a1.7 1.7 0 0 0-1.9-.3 1.7 1.7 0 0 0-1 1.6v.2h-4V21a1.7 1.7 0 0 0-1-1.6 1.7 1.7 0 0 0-1.9.3l-.1.1L4.2 17l.1-.1a1.7 1.7 0 0 0 .3-1.9A1.7 1.7 0 0 0 3 14H2.8v-4H3a1.7 1.7 0 0 0 1.6-1 1.7 1.7 0 0 0-.3-1.9L4.2 7 7 4.2l.1.1a1.7 1.7 0 0 0 1.9.3A1.7 1.7 0 0 0 10 3V2.8h4V3a1.7 1.7 0 0 0 1 1.6 1.7 1.7 0 0 0 1.9-.3l.1-.1L19.8 7l-.1.1a1.7 1.7 0 0 0-.3 1.9 1.7 1.7 0 0 0 1.6 1h.2v4H21a1.7 1.7 0 0 0-1.6 1Z"/>`,
    spark: `<path d="m12 3 1.2 4.1L17 9l-3.8 1.9L12 15l-1.2-4.1L7 9l3.8-1.9L12 3Z"/><path d="m18 15 .7 2.3L21 18l-2.3.7L18 21l-.7-2.3L15 18l2.3-.7L18 15Z"/>`,
    snow: `<path d="M12 5v14M7 8l10 8M17 8 7 16"/>`,
    storm: `<path d="M7 14h10a4 4 0 0 0 .4-8 6 6 0 0 0-11.4 2A3.5 3.5 0 0 0 7 14Z"/><path d="m11 14 2 4h-3l2 4"/>`,
    sun: `<circle cx="12" cy="12" r="3"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/>`,
    thermometer: `<path d="M14 14.8V5a3 3 0 0 0-6 0v9.8a5 5 0 1 0 6 0Z"/><path d="M11 8v9"/>`,
    wifi: `<path d="M3.5 17.5h10"/><path d="M4 17.5c-1.2 0-1.6-1.3-.4-1.8"/><path d="M13.5 17.5c0-2.3 1.2-3.3 3-3.3"/><path d="M16.5 14.2v-2.4M18.2 14.6v-2"/><path d="M9.5 16.8a4.3 4.3 0 1 0-4.3-4.3 2.8 2.8 0 0 0 2.8 2.8 1.5 1.5 0 0 0 1.5-1.5"/><path d="M19.5 9.5a3 3 0 0 1 2.2 2M20.2 7.3a5 5 0 0 1 3 3.2"/>`,
    lantern: `<path d="M10.5 4a1.5 1.5 0 0 1 3 0"/><path d="M8 7.5h8"/><path d="M8.8 7.5h6.4l-.7 9.5H9.5Z"/><path d="M9.3 17h5.4"/><path d="M12 10.2c1 .8 1 2.2 0 3-.9-.8-.9-2.2 0-3Z" fill="white" stroke="none"/>`,
    scroll: `<rect x="6" y="4" width="12" height="3.6" rx="1.8"/><rect x="6" y="16.4" width="12" height="3.6" rx="1.8"/><path d="M7.6 7.6v8.8M16.4 7.6v8.8"/><path d="M9.6 11h4.8M9.6 13.4h3.8"/>`,
    wrench: `<path d="M14.6 6.1a3.6 3.6 0 0 0-4.8 4.3l-4.9 4.9a1.6 1.6 0 0 0 2.3 2.3l4.9-4.9a3.6 3.6 0 0 0 4.3-4.8l-2.1 2.1-1.9-.2-.2-1.9Z"/>`,
    hourglass: `<path d="M7 4h10M7 20h10"/><path d="M8 4c0 3.6 4 4.4 4 8 0-3.6 4-4.4 4-8"/><path d="M8 20c0-3.6 4-4.4 4-8 0 3.6 4 4.4 4 8"/>`,
    wind: `<path d="M4 9h11a3 3 0 1 0-3-3"/><path d="M4 13h14a3 3 0 1 1-3 3"/><path d="M4 17h8"/>`,
};

function svgFor(inner) {
    return `<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="${SIZE}" height="${SIZE}" viewBox="0 0 24 24" fill="none" stroke="white" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
${inner}
</svg>`;
}

function raster(name, inner) {
    const resvg = new Resvg(svgFor(inner), {
        fitTo: { mode: "original" },
        background: "rgba(0,0,0,0)",
    });
    const img = resvg.render();
    if (img.width !== SIZE || img.height !== SIZE) {
        throw new Error(`${name}: expected ${SIZE}x${SIZE}, got ${img.width}x${img.height}`);
    }
    const rgba = img.pixels;
    const a8 = Buffer.alloc(SIZE * SIZE);
    for (let i = 0; i < SIZE * SIZE; i++) {
        a8[i] = rgba[i * 4 + 3];
    }
    return a8;
}

function dumpBytes(buf) {
    const lines = [];
    for (let i = 0; i < buf.length; i += 16) {
        const chunk = [...buf.subarray(i, i + 16)].map((b) => `0x${b.toString(16).padStart(2, "0")}`);
        lines.push(`    ${chunk.join(",")},`);
    }
    return lines.join("\n");
}

const names = Object.keys(ICONS);
const maps = {};
for (const name of names) {
    maps[name] = raster(name, ICONS[name]);
}

const h = `#ifndef UI_ICONS_H
#define UI_ICONS_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

${names.map((n) => `extern const lv_image_dsc_t ui_ico_${n};`).join("\n")}

#ifdef __cplusplus
}
#endif

#endif
`;

const cParts = [
    `#include "ui_icons.h"`,
    ``,
    `/* Rasterized from figma/src/App.tsx Icon() — 24x24 stroke 1.8, 2x A8. */`,
    ``,
];

for (const name of names) {
    const data = maps[name];
    cParts.push(`static const LV_ATTRIBUTE_MEM_ALIGN uint8_t ui_ico_${name}_map[] = {`);
    cParts.push(dumpBytes(data));
    cParts.push(`};`);
    cParts.push(``);
    cParts.push(`const lv_image_dsc_t ui_ico_${name} = {`);
    cParts.push(`    .header.magic = LV_IMAGE_HEADER_MAGIC,`);
    cParts.push(`    .header.cf = LV_COLOR_FORMAT_A8,`);
    cParts.push(`    .header.flags = 0,`);
    cParts.push(`    .header.w = ${SIZE},`);
    cParts.push(`    .header.h = ${SIZE},`);
    cParts.push(`    .header.stride = ${SIZE},`);
    cParts.push(`    .header.reserved_2 = 0,`);
    cParts.push(`    .data_size = sizeof(ui_ico_${name}_map),`);
    cParts.push(`    .data = ui_ico_${name}_map,`);
    cParts.push(`};`);
    cParts.push(``);
}

mkdirSync(dirname(OUT_C), { recursive: true });
writeFileSync(OUT_H, h);
writeFileSync(OUT_C, cParts.join("\n"));
console.log(`wrote ${names.length} icons ${SIZE}x${SIZE} A8`);
