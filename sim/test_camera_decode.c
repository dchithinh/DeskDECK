#include "camera/camera_decode.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void require_true(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "[FAIL] %s\n", message);
        exit(1);
    }
}

static void test_rgb565_packing(void)
{
    /* Hand-computed 5-6-5: red keeps its top 5 bits, green 6, blue 5. */
    require_true(camera_rgb565(0xFF, 0x00, 0x00) == 0xF800, "pure red packs to 0xF800");
    require_true(camera_rgb565(0x00, 0xFF, 0x00) == 0x07E0, "pure green packs to 0x07E0");
    require_true(camera_rgb565(0x00, 0x00, 0xFF) == 0x001F, "pure blue packs to 0x001F");
    require_true(camera_rgb565(0xFF, 0xFF, 0xFF) == 0xFFFF, "white packs to 0xFFFF");
    require_true(camera_rgb565(0x00, 0x00, 0x00) == 0x0000, "black packs to 0x0000");
    require_true(camera_rgb565(0x12, 0x34, 0x56) == 0x11AA,
                 "0x12,0x34,0x56 packs to 0x11AA");
}

static void test_cover_crop_landscape(void)
{
    camera_crop_t crop = {0};

    /* 640x480 source into 432x300 output: output is wider than the source
       aspect (1.44 vs 1.333), so the height is kept and the sides are cropped. */
    require_true(camera_cover_crop(640, 480, &crop), "640x480 crop succeeds");
    require_true(crop.width == 640, "landscape crop keeps the full width");
    require_true(crop.height == 444, "landscape crop trims height to 444");
    require_true(crop.x == 0, "landscape crop starts at x=0");
    require_true(crop.y == 18, "landscape crop is vertically centred at y=18");

    /* A tall source keeps its width and trims the height to the output aspect:
       480 * 300 / 432 = 333, centred at (640 - 333) / 2 = 153. */
    require_true(camera_cover_crop(480, 640, &crop), "480x640 crop succeeds");
    require_true(crop.width == 480, "portrait crop keeps the full width");
    require_true(crop.height == 333, "portrait crop trims height to 333");
    require_true(crop.x == 0, "portrait crop starts at x=0");
    require_true(crop.y == 153, "portrait crop is vertically centred at y=153");

    require_true(!camera_cover_crop(0, 480, &crop), "zero width is rejected");
    require_true(!camera_cover_crop(640, 0, &crop), "zero height is rejected");
}

static void test_blit_converts_and_scales(void)
{
    static uint8_t src[4 * 3 * 3];
    static uint8_t out[CAMERA_DECODE_OUT_BYTES];
    static uint16_t x_map[CAMERA_DECODE_OUT_WIDTH];
    static uint16_t y_map[CAMERA_DECODE_OUT_HEIGHT];
    camera_crop_t crop = {0};
    camera_blit_t blit;
    uint16_t pixel;

    /* 4x3 source in tjpgd BGR order: every pixel pure red (B=0,G=0,R=255),
       except the top-left one which is pure blue (B=255,G=0,R=0). */
    memset(src, 0, sizeof(src));
    for (size_t i = 0; i < sizeof(src); i += 3) {
        src[i + 2] = 0xFF;
    }
    src[0] = 0xFF; src[1] = 0x00; src[2] = 0x00;

    crop.x = 0;
    crop.y = 0;
    crop.width = 4;
    crop.height = 3;
    blit.crop = &crop;
    blit.src = src;
    blit.src_stride = 4 * 3;
    blit.x_map = x_map;
    blit.y_map = y_map;
    blit.out = out;
    blit.out_capacity = sizeof(out);

    camera_build_maps(&crop, x_map, y_map);

    require_true(camera_blit_rect(&blit, 0, 0, 3, 2), "full-source blit succeeds");

    /* Output is 432x300 from a 4x3 crop: the top-left pixel maps to source 0,0. */
    memcpy(&pixel, out, sizeof(pixel));
    require_true(pixel == 0x001F, "top-left source pixel stays blue");

    /* The last output pixel maps to the last source pixel: pure red. */
    memcpy(&pixel, out + CAMERA_DECODE_OUT_BYTES - 2, sizeof(pixel));
    require_true(pixel == 0xF800, "bottom-right source pixel stays red");

    /* A rect outside the crop draws nothing but still succeeds. */
    require_true(camera_blit_rect(&blit, 8, 8, 9, 9), "out-of-crop rect is ignored");

    /* Too small a destination is rejected. */
    blit.out_capacity = 2;
    require_true(!camera_blit_rect(&blit, 0, 0, 3, 2), "small destination is rejected");
}

/* tjpgd delivers one MCU rect at a time, and `bitmap` holds only that rect.
   Absolute source coordinates must be translated into rect-relative offsets. */
static void test_blit_mcu_rects_are_relative(void)
{
    static uint8_t mcu[2 * 2 * 3];
    static uint8_t out[CAMERA_DECODE_OUT_BYTES];
    static uint16_t x_map[CAMERA_DECODE_OUT_WIDTH];
    static uint16_t y_map[CAMERA_DECODE_OUT_HEIGHT];
    camera_crop_t crop = {0};
    camera_blit_t blit;
    uint16_t pixel;

    /* Treat the 2x2 rect as source pixels (4,6)-(5,7): all pure green. */
    for (size_t i = 0; i < sizeof(mcu); i += 3) {
        mcu[i + 0] = 0x00;
        mcu[i + 1] = 0xFF;
        mcu[i + 2] = 0x00;
    }

    crop.x = 4;
    crop.y = 6;
    crop.width = 2;
    crop.height = 2;
    blit.crop = &crop;
    blit.src = mcu;
    blit.src_stride = 2 * 3;
    blit.x_map = x_map;
    blit.y_map = y_map;
    blit.out = out;
    blit.out_capacity = sizeof(out);

    camera_build_maps(&crop, x_map, y_map);
    require_true(camera_blit_rect(&blit, 4, 6, 5, 7), "offset MCU rect blits");

    /* Every output pixel comes from this rect, so all of them are green. */
    memcpy(&pixel, out, sizeof(pixel));
    require_true(pixel == 0x07E0, "offset rect top-left is green");
    memcpy(&pixel, out + CAMERA_DECODE_OUT_BYTES - 2, sizeof(pixel));
    require_true(pixel == 0x07E0, "offset rect bottom-right is green");
}

/* A real 640x480 frame crops at y=18, so the MCU row covering source rows
   16..31 straddles the crop edge. The rect origin and the clamped crop origin
   differ there, which is what broke the coordinate translation. */
static void test_blit_rect_straddles_crop_edge(void)
{
    static uint8_t mcu[16 * 16 * 3];
    static uint8_t out[CAMERA_DECODE_OUT_BYTES];
    static uint16_t x_map[CAMERA_DECODE_OUT_WIDTH];
    static uint16_t y_map[CAMERA_DECODE_OUT_HEIGHT];
    camera_crop_t crop = {0};
    camera_blit_t blit;
    uint16_t pixel;

    /* 16x16 MCU whose own buffer starts at absolute source row 16. */
    for (size_t i = 0; i < sizeof(mcu); i += 3) {
        mcu[i + 0] = 0x00;
        mcu[i + 1] = 0xFF;
        mcu[i + 2] = 0x00;
    }

    crop.x = 0;
    crop.y = 18;   /* crop starts inside this MCU's rows */
    crop.width = 16;
    crop.height = 16;
    blit.crop = &crop;
    blit.src = mcu;
    blit.src_stride = 16 * 3;
    blit.x_map = x_map;
    blit.y_map = y_map;
    blit.out = out;
    blit.out_capacity = sizeof(out);

    camera_build_maps(&crop, x_map, y_map);
    require_true(camera_blit_rect(&blit, 0, 16, 15, 31), "straddling rect blits");

    memcpy(&pixel, out, sizeof(pixel));
    require_true(pixel == 0x07E0, "straddling rect keeps sampled pixels");
}

/* tjpgd emits B, G, R byte order, so the blit must map channels accordingly. */
static void test_blit_reads_bgr_source(void)
{
    static uint8_t src[3];
    static uint8_t out[CAMERA_DECODE_OUT_BYTES];
    static uint16_t x_map[CAMERA_DECODE_OUT_WIDTH];
    static uint16_t y_map[CAMERA_DECODE_OUT_HEIGHT];
    camera_crop_t crop = {0};
    camera_blit_t blit;
    uint16_t pixel;

    /* One source pixel in tjpgd order: B=0, G=0, R=255 -> pure red. */
    src[0] = 0x00;
    src[1] = 0x00;
    src[2] = 0xFF;

    crop.x = 0;
    crop.y = 0;
    crop.width = 1;
    crop.height = 1;
    blit.crop = &crop;
    blit.src = src;
    blit.src_stride = 3;
    blit.x_map = x_map;
    blit.y_map = y_map;
    blit.out = out;
    blit.out_capacity = sizeof(out);

    camera_build_maps(&crop, x_map, y_map);
    require_true(camera_blit_rect(&blit, 0, 0, 0, 0), "BGR source blits");

    memcpy(&pixel, out, sizeof(pixel));
    require_true(pixel == 0xF800, "BGR source byte 2 is the red channel");

    /* And the reverse: B=255, R=0 must be pure blue. */
    src[0] = 0xFF;
    src[1] = 0x00;
    src[2] = 0x00;
    require_true(camera_blit_rect(&blit, 0, 0, 0, 0), "BGR blue blits");
    memcpy(&pixel, out, sizeof(pixel));
    require_true(pixel == 0x001F, "BGR source byte 0 is the blue channel");
}

int main(void)
{
    test_rgb565_packing();
    test_cover_crop_landscape();
    test_blit_converts_and_scales();
    test_blit_mcu_rects_are_relative();
    test_blit_rect_straddles_crop_edge();
    test_blit_reads_bgr_source();
    printf("Camera decode tests passed\n");
    return 0;
}
