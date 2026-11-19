#include "camera/camera_stream.h"

#include <assert.h>
#include <stdio.h>

static const uint8_t s_jpeg_a[] = { 0xff, 0xd8, 0x11, 0x22, 0xff, 0xd9 };
static const uint8_t s_jpeg_b[] = { 0xff, 0xd8, 0x33, 0x44, 0xff, 0xd9 };

static void test_basic_lifecycle(void)
{
    static const uint8_t jpeg[] = { 0xff, 0xd8, 0xff, 0xd9 };
    camera_stream_t stream;

    camera_stream_init(&stream);
    assert(stream.state == CAMERA_STREAM_IDLE);
    assert(camera_stream_feed_jpeg(&stream, jpeg, sizeof(jpeg)));
    assert(stream.state == CAMERA_STREAM_LIVE);
    assert(stream.jpeg_len == sizeof(jpeg));
    camera_stream_stop(&stream);
    assert(stream.state == CAMERA_STREAM_IDLE);
}

/* Decoding costs real CPU, so a frame that arrives before the display has
   consumed the previous one must be dropped rather than decoded. */
static void test_stale_frames_are_dropped(void)
{
    camera_stream_t stream;

    camera_stream_init(&stream);

    /* Nothing consumed yet: the first frame is wanted. */
    assert(camera_stream_should_decode(&stream));

    assert(camera_stream_feed_jpeg(&stream, s_jpeg_a, sizeof(s_jpeg_a)));
    assert(!camera_stream_should_decode(&stream));

    /* The display consumed it (revision advanced): the next frame is wanted. */
    camera_stream_mark_presented(&stream);
    assert(camera_stream_should_decode(&stream));

    assert(camera_stream_feed_jpeg(&stream, s_jpeg_b, sizeof(s_jpeg_b)));
    assert(!camera_stream_should_decode(&stream));

    /* Presented and stopped: nothing is pending. */
    camera_stream_mark_presented(&stream);
    camera_stream_stop(&stream);
    assert(stream.state == CAMERA_STREAM_IDLE);
    assert(stream.jpeg_len == 0);
}

int main(void)
{
    test_basic_lifecycle();
    test_stale_frames_are_dropped();
    printf("Camera stream tests passed\n");
    return 0;
}
