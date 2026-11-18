#include "camera/camera_stream.h"

#include <assert.h>
#include <stdio.h>

int main(void)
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
    printf("Camera stream tests passed\n");
    return 0;
}
