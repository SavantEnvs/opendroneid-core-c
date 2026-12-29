// Fuzzes the 802.11 NAN service discovery action frame receiver.
#include <stdint.h>
#include <stddef.h>
#include "opendroneid.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    ODID_UAS_Data uas;
    char mac[6];
    odid_initUasData(&uas);
    odid_wifi_receive_message_pack_nan_action_frame(&uas, mac, data, size);
    return 0;
}
