"""Build LVGL ARGB8888 home artwork from the Figma preview assets."""

from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter
import math


ROOT = Path(__file__).resolve().parents[1]
PUBLIC = ROOT / "figma" / "public"
OUT_C = ROOT / "components" / "ui" / "src" / "ui_home_art.c"
OUT_H = ROOT / "components" / "ui" / "src" / "ui_home_art.h"


def descriptor(name: str, image: Image.Image) -> str:
    image = image.convert("RGBA")
    data = image.tobytes("raw", "BGRA")
    lines = []
    for offset in range(0, len(data), 16):
        chunk = data[offset : offset + 16]
        lines.append("    " + ", ".join(f"0x{byte:02x}" for byte in chunk) + ",")
    width, height = image.size
    return f"""static const LV_ATTRIBUTE_MEM_ALIGN uint8_t {name}_map[] = {{
{chr(10).join(lines)}
}};

const lv_image_dsc_t {name} = {{
    .header.magic = LV_IMAGE_HEADER_MAGIC,
    .header.cf = LV_COLOR_FORMAT_ARGB8888,
    .header.flags = 0,
    .header.w = {width},
    .header.h = {height},
    .header.stride = {width * 4},
    .header.reserved_2 = 0,
    .data_size = sizeof({name}_map),
    .data = {name}_map,
}};
"""


def figma_straw_mark() -> Image.Image:
    """Rasterize the paths in figma/src/App.tsx at high resolution."""
    scale = 8
    canvas = Image.new("RGBA", (64 * scale, 64 * scale), (0, 0, 0, 0))
    draw = ImageDraw.Draw(canvas)

    def point(x: float, y: float) -> tuple[int, int]:
        return round(x * scale), round(y * scale)

    def bezier(a, b, c, d):
        result = []
        for i in range(31):
            t = i / 30
            u = 1 - t
            result.append(point(
                u**3 * a[0] + 3 * u**2 * t * b[0] + 3 * u * t**2 * c[0] + t**3 * d[0],
                u**3 * a[1] + 3 * u**2 * t * b[1] + 3 * u * t**2 * c[1] + t**3 * d[1],
            ))
        return result

    blue = "#1A566F"
    gold = "#F5CC6D"
    for a, b in (((12, 48), (52, 16)), ((12, 16), (52, 48))):
        draw.line((point(*a), point(*b)), fill=blue, width=6 * scale)
        for x, y in (a, b):
            draw.ellipse((point(x - 3, y - 3), point(x + 3, y + 3)), fill=blue)

    draw.ellipse((point(15, 17), point(49, 51)), fill="#FFF7DF", outline=blue, width=3 * scale)
    crown = bezier((17, 25), (19, 13), (24, 8), (32, 8))
    crown += bezier((32, 8), (40, 8), (45, 13), (47, 25))[1:]
    draw.polygon(crown, fill=gold)
    draw.line(crown, fill=blue, width=3 * scale, joint="curve")
    band = bezier((16, 24), (23, 27), (41, 27), (48, 24))
    draw.line(band, fill="#D65744", width=5 * scale, joint="curve")
    brim = bezier((10, 27), (20, 31), (44, 31), (54, 27))
    draw.line(brim, fill=gold, width=6 * scale, joint="curve")
    for x, y in ((10, 27), (54, 27)):
        draw.ellipse((point(x - 3, y - 3), point(x + 3, y + 3)), fill=gold)
    for x in (26, 38):
        draw.ellipse((point(x - 2.7, 35 - 2.7), point(x + 2.7, 35 + 2.7)), fill=blue)
    draw.line((point(28, 44), point(36, 44)), fill=blue, width=2 * scale)
    draw.line((point(32, 41), point(32, 47)), fill=blue, width=2 * scale)
    return canvas.resize((52, 52), Image.Resampling.LANCZOS)


def voyage_sky() -> Image.Image:
    """Rasterize the approved Figma sea and localized sunset for LVGL."""
    width, height = 432, 203
    image = Image.new("RGBA", (width, height))
    pixels = image.load()
    stops = (
        (0.00, (0x12, 0x3B, 0x5D)),
        (0.50, (0x14, 0x57, 0x78)),
        (0.51, (0x07, 0x55, 0x6C)),
        (1.00, (0x06, 0x3C, 0x58)),
    )
    direction = (-math.sin(math.radians(8)), math.cos(math.radians(8)))
    corners = [x * direction[0] + y * direction[1]
               for x in (0, width - 1) for y in (0, height - 1)]
    lo, hi = min(corners), max(corners)
    glow_x, glow_y = width * .77, height * .42
    glow_radius = max(math.hypot(x - glow_x, y - glow_y)
                      for x in (0, width) for y in (0, height))

    def blend(a, b, amount):
        return tuple(round(x + (y - x) * amount) for x, y in zip(a, b))

    for y in range(height):
        for x in range(width):
            t = (x * direction[0] + y * direction[1] - lo) / (hi - lo)
            for (start, color_a), (end, color_b) in zip(stops, stops[1:]):
                if t <= end:
                    sea = blend(color_a, color_b, max(0, (t - start) / (end - start)))
                    break
            r = math.hypot(x - glow_x, y - glow_y) / glow_radius
            if r <= .10:
                glow, alpha = (0xF8, 0xC7, 0x71), 1.0
            elif r <= .11:
                glow, alpha = blend((0xF8, 0xC7, 0x71), (0xE3, 0x9C, 0x6F), (r - .10) / .01), 1.0
            elif r <= .18:
                glow, alpha = (0xE3, 0x9C, 0x6F), 1.0
            elif r < .38:
                glow, alpha = (0xE3, 0x9C, 0x6F), (.38 - r) / .20
            else:
                glow, alpha = sea, 0.0
            pixels[x, y] = (*blend(sea, glow, alpha), 255)

    overlay = Image.new("RGBA", image.size)
    waves = ImageDraw.Draw(overlay)
    for y in range(125, height + 20, 25):
        waves.line(((0, y), (width, y - 30)), fill=(228, 245, 220, 26), width=2)
    image = Image.alpha_composite(image, overlay)
    mask = Image.new("L", image.size)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, width - 1, height - 1), radius=18, fill=255)
    image.putalpha(mask)
    return image


def crew_button_surface(width: int, height: int = 63) -> Image.Image:
    """Render the complete Figma crew-button CSS surface at device resolution."""
    margin = 12
    size = (width + margin * 2, height + margin * 2)
    x, y = margin, margin
    mask = Image.new("L", size)
    ImageDraw.Draw(mask).rounded_rectangle((x, y + 6, x + width - 1,
                                            y + height + 5), radius=11, fill=255)
    blur = mask.filter(ImageFilter.GaussianBlur(8))
    soft = Image.new("RGBA", size, (56, 37, 19, 0))
    soft_alpha = blur.point(lambda value: round(value * .18))
    alpha_pixels = soft_alpha.load()
    rounded_limit = Image.new("L", size)
    ImageDraw.Draw(rounded_limit).rounded_rectangle(
        (x - 4, y - 4, x + width + 3, y + height + 11),
        radius=15, fill=255,
    )
    rounded_limit = rounded_limit.filter(ImageFilter.GaussianBlur(2))
    limit_pixels = rounded_limit.load()
    for py in range(size[1]):
        for px in range(size[0]):
            edge = min(px, py, size[0] - 1 - px, size[1] - 1 - py)
            taper = min(1.0, edge / 8)
            alpha_pixels[px, py] = round(
                alpha_pixels[px, py] * taper * limit_pixels[px, py] / 255
            )
    soft.putalpha(soft_alpha)
    hard_mask = Image.new("L", size)
    ImageDraw.Draw(hard_mask).rounded_rectangle((x, y + 3, x + width - 1,
                                                 y + height + 2), radius=11, fill=255)
    hard = Image.new("RGBA", size, (155, 113, 70, 0))
    hard.putalpha(hard_mask)
    image = Image.alpha_composite(soft, hard)

    fill = Image.new("RGBA", size)
    fill_pixels = fill.load()
    start, end = (0xFF, 0xF9, 0xE6), (0xED, 0xDB, 0xB6)
    dx, dy = math.sin(math.radians(145)), -math.cos(math.radians(145))
    extent = (width - 1) * dx + (height - 1) * dy
    for py in range(height):
        for px in range(width):
            t = (px * dx + py * dy) / extent
            color = tuple(round(a + (b - a) * t) for a, b in zip(start, end))
            fill_pixels[x + px, y + py] = (*color, 255)
    fill_mask = Image.new("L", size)
    ImageDraw.Draw(fill_mask).rounded_rectangle((x, y, x + width - 1,
                                                 y + height - 1), radius=11, fill=255)
    fill.putalpha(fill_mask)
    image = Image.alpha_composite(image, fill)

    marks = Image.new("RGBA", size)
    draw = ImageDraw.Draw(marks)
    bounds = (x, y, x + width - 1, y + height - 1)
    draw.rounded_rectangle(bounds, radius=11, outline=(174, 133, 81, 255), width=2)
    draw.rounded_rectangle((x + 2, y + 2, x + width - 3, y + height - 3),
                           radius=9, outline=(255, 245, 213, 220), width=2)
    stitch = (130, 86, 45, 56)
    for px in range(12, width - 12, 7):
        draw.line((x + px, y + 5, x + min(px + 3, width - 12), y + 5), fill=stitch)
        draw.line((x + px, y + height - 6,
                   x + min(px + 3, width - 12), y + height - 6), fill=stitch)
    for py in range(12, height - 12, 7):
        draw.line((x + 5, y + py, x + 5, y + min(py + 3, height - 12)), fill=stitch)
        draw.line((x + width - 6, y + py, x + width - 6,
                   y + min(py + 3, height - 12)), fill=stitch)
    return Image.alpha_composite(image, marks)


ship = Image.open(PUBLIC / "grand-voyage-straw-flag.png")
ship.thumbnail((390, 270), Image.Resampling.LANCZOS)
if ship.size != (390, 270):
    ship = ship.resize((390, 270), Image.Resampling.LANCZOS)

sheet = Image.open(PUBLIC / "crew-medallions.png").convert("RGBA")
names = ("robin", "nami", "brook", "franky", "snail", "luffy", "zoro")
sheet_cell = {"nami": (1, 0), "brook": (2, 0), "franky": (0, 1),
              "snail": (1, 1), "luffy": (2, 1), "zoro": (0, 0)}
medallion_mask = Image.new("L", (200, 200))
ImageDraw.Draw(medallion_mask).ellipse((0, 0, 199, 199), fill=255)
medallion_mask = medallion_mask.resize((50, 50), Image.Resampling.LANCZOS)
images = [("ui_home_logo", figma_straw_mark()), ("ui_home_ship", ship),
          ("ui_home_sea", voyage_sky()),
          ("ui_home_button_small", crew_button_surface(138)),
          ("ui_home_button_medium", crew_button_surface(210)),
          ("ui_home_button_large", crew_button_surface(211)),
          ("ui_home_button_done", crew_button_surface(70, 34))]
for index, name in enumerate(names):
    if name == "robin":
        cameo = Image.open(PUBLIC / "crew-robin-medallion.png").convert("RGBA")
    else:
        col, row = sheet_cell[name]
        cameo = sheet.crop((col * 512, row * 512, (col + 1) * 512, (row + 1) * 512))
    medallion = cameo.resize((50, 50), Image.Resampling.LANCZOS)
    if name == "robin":
        medallion.putalpha(medallion_mask)
    images.append((f"ui_home_{name}", medallion))

OUT_H.write_text(
    "#ifndef UI_HOME_ART_H\n#define UI_HOME_ART_H\n\n#include \"lvgl.h\"\n\n"
    + "".join(f"extern const lv_image_dsc_t {name};\n" for name, _ in images)
    + "\n#endif\n",
    encoding="utf-8",
)
OUT_C.write_text(
    '#include "ui_home_art.h"\n\n' + "\n".join(descriptor(name, img) for name, img in images),
    encoding="utf-8",
)
print(f"Generated {OUT_C} ({OUT_C.stat().st_size:,} bytes)")
