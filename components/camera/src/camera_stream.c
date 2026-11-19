#include "camera/camera_stream.h"

#include <string.h>

#define CAMERA_JPEG_MAX_BYTES (64u * 1024u)

static uint8_t s_jpeg[CAMERA_JPEG_MAX_BYTES];

void camera_stream_init(camera_stream_t *stream)
{
    if (stream == NULL) return;
    memset(stream, 0, sizeof(*stream));
    stream->state = CAMERA_STREAM_IDLE;
}

bool camera_stream_feed_jpeg(camera_stream_t *stream, const uint8_t *jpeg, size_t len)
{
    if (stream == NULL || jpeg == NULL || len < 4 || len > sizeof(s_jpeg) ||
        jpeg[0] != 0xff || jpeg[1] != 0xd8 || jpeg[len - 2] != 0xff || jpeg[len - 1] != 0xd9) {
        if (stream != NULL) stream->state = CAMERA_STREAM_ERROR;
        return false;
    }
    memcpy(s_jpeg, jpeg, len);
    stream->jpeg = s_jpeg;
    stream->jpeg_len = len;
    stream->state = CAMERA_STREAM_LIVE;
    stream->published++;
    return true;
}

bool camera_stream_should_decode(const camera_stream_t *stream)
{
    if (stream == NULL) {
        return false;
    }
    /* Decode only when no published frame is still waiting for the display. */
    return stream->published == stream->presented;
}

void camera_stream_mark_presented(camera_stream_t *stream)
{
    if (stream == NULL) {
        return;
    }
    stream->presented = stream->published;
}

void camera_stream_stop(camera_stream_t *stream)
{
    if (stream == NULL) return;
    stream->jpeg = NULL;
    stream->jpeg_len = 0;
    stream->state = CAMERA_STREAM_IDLE;
}
