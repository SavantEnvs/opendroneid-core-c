// Fuzzes the single-message decoder (decodeOpenDroneID) over consecutive 25-byte messages.
//
// decodeOpenDroneID() takes no length: for a PACKED message it casts the pointer to
// ODID_MessagePack_encoded and reads a whole pack (header plus up to ODID_PACK_MAX_MESSAGES
// messages). Its contract is therefore a buffer of at least sizeof(ODID_MessagePack_encoded)
// bytes, which is what real callers (e.g. wifi.c) pass. Each 25-byte slice is copied into a
// zero-padded buffer of that size so the call satisfies the contract; nothing is skipped.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "opendroneid.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    ODID_UAS_Data uas;
    odid_initUasData(&uas);
    for (size_t off = 0; off + ODID_MESSAGE_SIZE <= size; off += ODID_MESSAGE_SIZE) {
        uint8_t buf[sizeof(ODID_MessagePack_encoded)];
        memset(buf, 0, sizeof(buf));
        memcpy(buf, data + off, ODID_MESSAGE_SIZE);
        decodeOpenDroneID(&uas, buf);
    }
    return 0;
}
