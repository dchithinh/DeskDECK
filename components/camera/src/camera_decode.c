#include "camera/camera_decode.h"

uint16_t camera_rgb565(uint8_t r, uint8_t g, uint8_t b)
{
    return (uint16_t)(((uint16_t)(r & 0xF8u) << 8) |
                      ((uint16_t)(g & 0xFCu) << 3) |
                      (uint16_t)(b >> 3));
}

bool camera_cover_crop(uint16_t src_width, uint16_t src_height, camera_crop_t *crop)
{
    if (crop == NULL || src_width == 0 || src_height == 0) {
        return false;
    }
    if ((uint32_t)src_width * CAMERA_DECODE_OUT_HEIGHT >
        (uint32_t)src_height * CAMERA_DECODE_OUT_WIDTH) {
        /* Source is wider than the preview: keep the height, trim the sides. */
        crop->height = src_height;
        crop->width = (uint16_t)((uint32_t)src_height * CAMERA_DECODE_OUT_WIDTH /
                                 CAMERA_DECODE_OUT_HEIGHT);
        crop->x = (uint16_t)((src_width - crop->width) / 2u);
        crop->y = 0;
    } else {
        /* Source is taller: keep the width, trim the top and bottom. */
        crop->width = src_width;
        crop->height = (uint16_t)((uint32_t)src_width * CAMERA_DECODE_OUT_HEIGHT /
                                  CAMERA_DECODE_OUT_WIDTH);
        crop->x = 0;
        crop->y = (uint16_t)((src_height - crop->height) / 2u);
    }
    return crop->width != 0 && crop->height != 0;
}

void camera_build_maps(const camera_crop_t *crop, uint16_t *x_map, uint16_t *y_map)
{
    uint32_t i;

    if (crop == NULL) {
        return;
    }
    if (x_map != NULL) {
        for (i = 0; i < CAMERA_DECODE_OUT_WIDTH; i++) {
            x_map[i] = (uint16_t)(crop->x + i * crop->width / CAMERA_DECODE_OUT_WIDTH);
        }
    }
    if (y_map != NULL) {
        for (i = 0; i < CAMERA_DECODE_OUT_HEIGHT; i++) {
            y_map[i] = (uint16_t)(crop->y + i * crop->height / CAMERA_DECODE_OUT_HEIGHT);
        }
    }
}

bool camera_blit_rect(const camera_blit_t *blit, uint16_t left, uint16_t top,
                      uint16_t right, uint16_t bottom)
{
    uint16_t crop_right;
    uint16_t crop_bottom;
    uint16_t out_x1;
    uint16_t out_x2;
    uint16_t out_y1;
    uint16_t out_y2;
    size_t stride;
    uint16_t y;
    /* `src` is the MCU rect's own origin; keep it to translate absolute
       source coordinates into rect-relative offsets after clamping. */
    uint16_t rect_x;
    uint16_t rect_y;
    if (blit == NULL || blit->crop == NULL || blit->src == NULL || blit->out == NULL ||
        blit->x_map == NULL || blit->y_map == NULL) {
        return false;
    }
    if (blit->out_capacity < CAMERA_DECODE_OUT_BYTES) {
        return false;
    }

    rect_x = left;
    rect_y = top;
    crop_right = (uint16_t)(blit->crop->x + blit->crop->width - 1u);
    crop_bottom = (uint16_t)(blit->crop->y + blit->crop->height - 1u);
    if (left < blit->crop->x) {
        left = blit->crop->x;
    }
    if (top < blit->crop->y) {
        top = blit->crop->y;
    }
    if (right > crop_right) {
        right = crop_right;
    }
    if (bottom > crop_bottom) {
        bottom = crop_bottom;
    }
    if (left > right || top > bottom) {
        return true; /* Outside the crop: nothing to draw. */
    }

    /* Narrow the output range to the rows/columns that map into this rect. */
    out_x1 = CAMERA_DECODE_OUT_WIDTH;
    out_x2 = 0;
    for (uint16_t x = 0; x < CAMERA_DECODE_OUT_WIDTH; x++) {
        uint16_t sx = blit->x_map[x];

        if (sx >= left && sx <= right) {
            if (x < out_x1) {
                out_x1 = x;
            }
            out_x2 = x;
        }
    }
    out_y1 = CAMERA_DECODE_OUT_HEIGHT;
    out_y2 = 0;
    for (uint16_t row = 0; row < CAMERA_DECODE_OUT_HEIGHT; row++) {
        uint16_t sy = blit->y_map[row];

        if (sy >= top && sy <= bottom) {
            if (row < out_y1) {
                out_y1 = row;
            }
            out_y2 = row;
        }
    }
    if (out_x1 > out_x2 || out_y1 > out_y2) {
        return true;
    }

    stride = (size_t)CAMERA_DECODE_OUT_WIDTH * 2u;
    for (y = out_y1; y <= out_y2; y++) {
        /* `src` is the MCU rect's own origin, so translate absolute source
           coordinates into rect-relative offsets. */
        const uint8_t *row_src = blit->src +
            (size_t)(blit->y_map[y] - rect_y) * blit->src_stride;
        uint8_t *row_out = blit->out + (size_t)y * stride;

        for (uint16_t x = out_x1; x <= out_x2; x++) {
            const uint8_t *px = row_src + (size_t)(blit->x_map[x] - rect_x) * 3u;
            /* tjpgd emits B, G, R per pixel. */
            uint16_t packed = camera_rgb565(px[2], px[1], px[0]);

            row_out[(size_t)x * 2u] = (uint8_t)(packed & 0xFFu);
            row_out[(size_t)x * 2u + 1u] = (uint8_t)(packed >> 8);
        }
    }
    return true;
}
