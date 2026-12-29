// Fuzzes MAVLink v2 framing + OPEN_DRONE_ID_* decode + conversion via the library's own byte-stream entry point.
#include <stdint.h>
#include <stddef.h>
#include "mav2odid.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    mav2odid_t m2o;
    mavlink_status_t *st = mavlink_get_channel_status(MAVLINK_COMM_0);
    mavlink_reset_channel_status(MAVLINK_COMM_0); // per-input: parser state must not carry over
    (void)st;
    m2o_init(&m2o);
    for (size_t i = 0; i < size; i++)
        m2o_parseMavlink(&m2o, data[i]);
    uint8_t out[ODID_MESSAGE_SIZE];
    m2o_cycleMessages(&m2o, out);
    m2o_collectMessagePack(&m2o);
    return 0;
}
