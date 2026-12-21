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
/* Digits plus "h", "m" and space for durations such as "2h 05m". */
const DIGITS_HM = "0x20,0x30-0x39,0x68,0x6D";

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
    { file: "Fredoka-Bold.ttf", size: 23, name: "ui_font_home_title", range: ASCII },
    { file: "Fredoka-Bold.ttf", size: 14, name: "ui_font_home_button", range: ASCII },
    { file: "Fredoka-Bold.ttf", size: 9, name: "ui_font_home_section", range: ASCII },
    { file: "DMSans-Black.ttf", size: 9, name: "ui_font_home_brand", range: ASCII },
    { file: "DMSans-Black.ttf", size: 8, name: "ui_font_home_meta", range: ASCII },
    /* Focus voyage screens (figma Focus/Logbook/Chart/Voyage plan). */
    /* DMSans-Bold.ttf is DMSans.ttf instanced at wght 700 / opsz 11 (fontTools varLib.instancer). */
    { file: "DMSans-Bold.ttf", size: 11, name: "ui_font_dm_bold_11", range: ASCII },
    { file: "Fredoka-Bold.ttf", size: 11, name: "ui_font_fredoka_11", range: ASCII },
    { file: "Fredoka-Bold.ttf", size: 13, name: "ui_font_fredoka_13", range: ASCII },
    { file: "Fredoka-Bold.ttf", size: 16, name: "ui_font_fredoka_16", range: ASCII },
    { file: "Fredoka-Bold.ttf", size: 19, name: "ui_font_fredoka_19", range: ASCII },
    { file: "Fredoka-Bold.ttf", size: 22, name: "ui_font_fredoka_22", range: ASCII },
    { file: "Fredoka-Bold.ttf", size: 24, name: "ui_font_fredoka_24", range: ASCII },
    { file: "Fredoka-Bold.ttf", size: 26, name: "ui_font_fredoka_26", range: DIGITS_HM },
    { file: "Fredoka-Bold.ttf", size: 34, name: "ui_font_fredoka_34", range: DIGITS_HM },
    { file: "Fredoka-Bold.ttf", size: 38, name: "ui_font_fredoka_38", range: DIGITS_HM },
    { file: "Fredoka-Bold.ttf", size: 40, name: "ui_font_fredoka_40", range: CLOCK },
    /* Weather Lookout + City screens. */
    { file: "Fredoka-Bold.ttf", size: 15, name: "ui_font_fredoka_15", range: ASCII, weather: true },
    { file: "DMSans-Bold.ttf", size: 12, name: "ui_font_dm_bold_12", range: ASCII, weather: true },
];

mkdirSync(FONT_DIR, { recursive: true });

for (const job of JOBS) {
    if (process.argv.includes("--home") && !job.name.startsWith("ui_font_home_")) continue;
    if (process.argv.includes("--focus") && !job.name.startsWith("ui_font_fredoka_") && job.name !== "ui_font_dm_bold_11") continue;
    if (process.argv.includes("--weather") && !job.weather) continue;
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
extern const lv_font_t ui_font_home_title;
extern const lv_font_t ui_font_home_button;
extern const lv_font_t ui_font_home_section;
extern const lv_font_t ui_font_home_brand;
extern const lv_font_t ui_font_home_meta;
extern const lv_font_t ui_font_dm_bold_11;
extern const lv_font_t ui_font_fredoka_11;
extern const lv_font_t ui_font_fredoka_13;
extern const lv_font_t ui_font_fredoka_16;
extern const lv_font_t ui_font_fredoka_19;
extern const lv_font_t ui_font_fredoka_22;
extern const lv_font_t ui_font_fredoka_24;
extern const lv_font_t ui_font_fredoka_26;
extern const lv_font_t ui_font_fredoka_34;
extern const lv_font_t ui_font_fredoka_38;
extern const lv_font_t ui_font_fredoka_40;
extern const lv_font_t ui_font_fredoka_15;
extern const lv_font_t ui_font_dm_bold_12;

#ifdef __cplusplus
}
#endif

#endif
`;
writeFileSync(join(OUT_DIR, "ui_fonts.h"), header);
console.log("wrote ui_fonts.h");
