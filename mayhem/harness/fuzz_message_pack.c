// Fuzzes the ODID message pack parser (wifi.c) and every per-type decoder behind it.
#include <stdint.h>
#include <stddef.h>
#include "opendroneid.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    ODID_UAS_Data uas;
    odid_initUasData(&uas);
    odid_message_process_pack(&uas, data, size);
    return 0;
}
