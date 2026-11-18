#ifndef CAMERA_STREAM_H
#define CAMERA_STREAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    CAMERA_STREAM_IDLE = 0,
    CAMERA_STREAM_CONNECTING,
    CAMERA_STREAM_LIVE,
    CAMERA_STREAM_ERROR,
} camera_stream_state_t;

typedef struct {
    camera_stream_state_t state;
    const uint8_t *jpeg;
    size_t jpeg_len;
} camera_stream_t;

void camera_stream_init(camera_stream_t *stream);
bool camera_stream_feed_jpeg(camera_stream_t *stream, const uint8_t *jpeg, size_t len);
void camera_stream_stop(camera_stream_t *stream);

#endif
