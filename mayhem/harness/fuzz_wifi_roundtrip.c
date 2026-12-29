// Decodes a message pack; if valid, re-encodes it into NAN action and beacon frames in a small buffer,
// and feeds the NAN frame back through the receiver.
#include <stdint.h>
#include <stddef.h>
#include "opendroneid.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    ODID_UAS_Data uas, back;
    char mac[6] = {1, 2, 3, 4, 5, 6}, rmac[6];
    uint8_t buf[512];

    odid_initUasData(&uas);
    if (odid_message_process_pack(&uas, data, size) < 0)
        return 0;
    int n = odid_wifi_build_message_pack_nan_action_frame(&uas, mac, 1, buf, sizeof(buf));
    if (n > 0) {
        odid_initUasData(&back);
        odid_wifi_receive_message_pack_nan_action_frame(&back, rmac, buf, (size_t)n);
    }
    odid_wifi_build_message_pack_beacon_frame(&uas, mac, "RID", 3, 0x64, 1, buf, sizeof(buf));
    uint8_t small[64];
    odid_wifi_build_message_pack_nan_action_frame(&uas, mac, 2, small, sizeof(small));
    return 0;
}
