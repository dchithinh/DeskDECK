#ifndef DECK_HUB_H
#define DECK_HUB_H

#include "deck/deck.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HUB_OUTBOX_QUEUE_LEN 16
#define HUB_TOPIC_MAX_LEN    64
#define HUB_PAYLOAD_MAX_LEN  128

typedef enum {
    HUB_STATUS_DISCONNECTED = 0,
    HUB_STATUS_CONNECTING,
    HUB_STATUS_CONNECTED,
    HUB_STATUS_ERROR,
} hub_status_t;

typedef struct {
    uint32_t req_seq;          /* Monotonic sequence id for this command */
    deck_id_t obj_id;          /* Target object */
    deck_type_t obj_type;      /* Type (LIGHT, FAN, etc.) */
    deck_act_t act;            /* Action */
    deck_act_arg_t arg;        /* Action argument */
    uint32_t timestamp;        /* Time of enqueue */
} hub_job_t;

/* Transport abstraction: easily swap between Mock, MQTT, REST, etc. */
typedef struct {
    const char *name;
    bool (*init)(void);
    bool (*connect)(const char *uri);
    bool (*publish)(const char *topic, const char *payload, int qos);
    bool (*disconnect)(void);
    hub_status_t (*status)(void);
} hub_transport_t;

bool hub_init(void);
bool hub_enqueue_action(const hub_job_t *job);
hub_status_t hub_get_status(void);
void hub_set_transport(const hub_transport_t *transport);

#ifdef __cplusplus
}
#endif

#endif /* DECK_HUB_H */
