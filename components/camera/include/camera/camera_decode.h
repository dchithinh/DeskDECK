#ifndef CAMERA_DECODE_H
#define CAMERA_DECODE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Fixed preview geometry. The panel is RGB565, so a frame is 2 bytes per pixel. */
#define CAMERA_DECODE_OUT_WIDTH  432u
#define CAMERA_DECODE_OUT_HEIGHT 300u
#define CAMERA_DECODE_OUT_BYTES \
    (CAMERA_DECODE_OUT_WIDTH * CAMERA_DECODE_OUT_HEIGHT * 2u)

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
} camera_crop_t;

typedef struct {
    const uint8_t *src;   /* RGB888 source plane */
    uint16_t src_stride;  /* bytes per source row */
    const camera_crop_t *crop;
    const uint16_t *x_map; /* CAMERA_DECODE_OUT_WIDTH source columns */
    const uint16_t *y_map; /* CAMERA_DECODE_OUT_HEIGHT source rows */
    uint8_t *out;          /* RGB565 destination of CAMERA_DECODE_OUT_BYTES */
    size_t out_capacity;
} camera_blit_t;

/* Centered cover crop: match the output aspect ratio, discarding the long edge. */
bool camera_cover_crop(uint16_t src_width, uint16_t src_height, camera_crop_t *crop);

/* Source column/row for every output pixel. Built once per frame so the blit
   inner loop needs no division. */
void camera_build_maps(const camera_crop_t *crop, uint16_t *x_map, uint16_t *y_map);

/* Map one decoded MCU rect (inclusive source bounds) into the output as RGB565. */
bool camera_blit_rect(const camera_blit_t *blit, uint16_t left, uint16_t top,
                      uint16_t right, uint16_t bottom);

/* Pack 8-bit RGB into RGB565 (5-6-5, red in the high bits). */
uint16_t camera_rgb565(uint8_t r, uint8_t g, uint8_t b);

#endif
