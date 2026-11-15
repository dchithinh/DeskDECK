import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { spawnSync } from "node:child_process";

const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const FONT_DIR = join(ROOT, "tools", "figma_fonts");
const OUT_DIR = join(ROOT, "components", "ui", "src");
/* ASCII + degree (°), multiply (×) and bullet (•, LVGL password mask). */
const ASCII = "0x20-0x7E,0xB0,0xD7,0x2022";
const CLOCK = "0x20,0x25,0x2B,0x2D-0x3A,0xB0,0x43";

const JOBS = [
    { file: "DMSans-Medium.ttf", size: 11, name: "ui_font_dm_11", range: ASCII },
    { file: "DMSans-Medium.ttf", size: 14, name: "ui_font_dm_14", range: ASCII },
    { file: "DMSans-Medium.ttf", size: 16, name: "ui_font_dm_16", range: ASCII },
    { file: "DMSans-Medium.ttf", size: 18, name: "ui_font_dm_18", range: ASCII },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 12, name: "ui_font_sg_12", range: ASCII },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 16, name: "ui_font_sg_16", range: ASCII },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 22, name: "ui_font_sg_22", range: ASCII },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 27, name: "ui_font_sg_27", range: ASCII },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 42, name: "ui_font_sg_42", range: CLOCK },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 48, name: "ui_font_sg_48", range: CLOCK },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 54, name: "ui_font_sg_54", range: CLOCK },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 68, name: "ui_font_sg_68", range: "0x30-0x39" },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 128, name: "ui_font_sg_128", range: "0x30-0x39" },
    { file: "SpaceGrotesk-SemiBold.ttf", size: 174, name: "ui_font_sg_174", range: "0x30-0x39" },
];

mkdirSync(FONT_DIR, { recursive: true });

for (const job of JOBS) {
    const out = join(OUT_DIR, `${job.name}.c`);
    const args = [
        "lv_font_conv",
        "--font",
        join(FONT_DIR, job.file),
        "--size",
        String(job.size),
        "--bpp",
        "4",
        "--format",
        "lvgl",
        "--lv-include",
        "lvgl.h",
        "--range",
        job.range,
        "--no-compress",
        "--no-prefilter",
        "-o",
        out,
    ];
    console.log(job.name);
    const r = spawnSync("npx", ["--yes", ...args], {
        cwd: FONT_DIR,
        stdio: "inherit",
        shell: true,
    });
    if (r.status !== 0) {
        process.exit(r.status ?? 1);
    }
}

const header = `#ifndef UI_FONTS_H
#define UI_FONTS_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const lv_font_t ui_font_dm_11;
extern const lv_font_t ui_font_dm_14;
extern const lv_font_t ui_font_dm_16;
extern const lv_font_t ui_font_dm_18;
extern const lv_font_t ui_font_sg_12;
extern const lv_font_t ui_font_sg_16;
extern const lv_font_t ui_font_sg_22;
extern const lv_font_t ui_font_sg_27;
extern const lv_font_t ui_font_sg_42;
extern const lv_font_t ui_font_sg_48;
extern const lv_font_t ui_font_sg_54;
extern const lv_font_t ui_font_sg_68;
extern const lv_font_t ui_font_sg_128;
extern const lv_font_t ui_font_sg_174;

#ifdef __cplusplus
}
#endif

#endif
`;
writeFileSync(join(OUT_DIR, "ui_fonts.h"), header);
console.log("wrote ui_fonts.h");
