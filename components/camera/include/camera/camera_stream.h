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
    uint32_t published;  /* frames handed to the display */
    uint32_t presented;  /* frames the display actually consumed */
} camera_stream_t;

void camera_stream_init(camera_stream_t *stream);
bool camera_stream_feed_jpeg(camera_stream_t *stream, const uint8_t *jpeg, size_t len);
void camera_stream_stop(camera_stream_t *stream);

/* True when new frame data is worth decoding: nothing is waiting to be
   presented, so the decode would actually reach the panel. */
bool camera_stream_should_decode(const camera_stream_t *stream);
/* Record that the display consumed the published frame. */
void camera_stream_mark_presented(camera_stream_t *stream);

#endif
