// Fuzzes the MAVLink -> ODID converters: first byte picks the message, the rest fills the mavlink struct.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "mav2odid.h"

#define CASE(n, type, call)                                   \
    case n: {                                                 \
        type m;                                               \
        memset(&m, 0, sizeof(m));                             \
        memcpy(&m, data, size < sizeof(m) ? size : sizeof(m)); \
        call(&m2o, &m);                                       \
        break;                                                \
    }

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size < 1)
        return -1;
    uint8_t sel = data[0] % 8;
    data++;
    size--;

    mav2odid_t m2o;
    m2o_init(&m2o);
    switch (sel) {
    CASE(0, mavlink_open_drone_id_basic_id_t, m2o_basicId)
    CASE(1, mavlink_open_drone_id_location_t, m2o_location)
    CASE(2, mavlink_open_drone_id_authentication_t, m2o_authentication)
    CASE(3, mavlink_open_drone_id_self_id_t, m2o_selfId)
    CASE(4, mavlink_open_drone_id_system_t, m2o_system)
    CASE(5, mavlink_open_drone_id_operator_id_t, m2o_operatorId)
    CASE(6, mavlink_open_drone_id_message_pack_t, m2o_messagePack)
    default: {
        // Drive the scheduler / pack collector with a mixed state.
        mavlink_open_drone_id_basic_id_t b;
        memset(&b, 0, sizeof(b));
        memcpy(&b, data, size < sizeof(b) ? size : sizeof(b));
        m2o_basicId(&m2o, &b);
        break;
    }
    }
    uint8_t out[ODID_MESSAGE_SIZE];
    for (int i = 0; i < 4; i++)
        m2o_cycleMessages(&m2o, out);
    m2o_collectMessagePack(&m2o);
    return 0;
}
