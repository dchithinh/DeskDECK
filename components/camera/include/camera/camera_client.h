#ifndef CAMERA_CLIENT_H
#define CAMERA_CLIENT_H

#include "camera/camera_decode.h"

#include "deck/deck.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CAMERA_FRAME_MAX_BYTES (256u * 1024u)
#define CAMERA_RENDER_MAX_WIDTH CAMERA_DECODE_OUT_WIDTH
#define CAMERA_RENDER_MAX_HEIGHT CAMERA_DECODE_OUT_HEIGHT
#define CAMERA_RENDER_MAX_BYTES CAMERA_DECODE_OUT_BYTES

typedef enum {
    CAMERA_CLIENT_IDLE,
    CAMERA_CLIENT_CONNECTING,
    CAMERA_CLIENT_LIVE,
    CAMERA_CLIENT_RETRYING,
} camera_client_status_t;

typedef enum {
    CAMERA_PTZ_UP = 0,
    CAMERA_PTZ_DOWN = 1,
    CAMERA_PTZ_LEFT = 2,
    CAMERA_PTZ_RIGHT = 3,
} camera_ptz_dir_t;

bool camera_client_start(const deck_camera_config_t *config);
void camera_client_stop(void);
camera_client_status_t camera_client_status(void);
size_t camera_client_copy_frame(uint8_t *destination, size_t capacity, uint32_t *revision,
                                uint16_t *width, uint16_t *height);

/* Pan/tilt control sent to the camera gateway (same host/port as the stream).
   start=true begins a continuous move in 'dir'; start=false stops any move.
   Non-blocking and safe to call from the UI thread: the request is queued and
   a small background task performs the HTTP GET. No-op in the simulator. */
void camera_client_ptz(camera_ptz_dir_t dir, bool start);

#endif
