// Fuzzes the GB 46750-2025 beacon scanner and decoder, then re-encodes what decoded.
#include <stdint.h>
#include <stddef.h>
#include "opendroneidcn.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    DroneRIDData_t d;
    uint8_t ver = 0;
    size_t off = 0, len = 0;
    const uint8_t *p = data;
    size_t n = size;

    if (CN46750_FindPacket(data, size, &off, &len) && off <= size && len <= size - off) {
        p = data + off;
        n = len;
    }
    if (CN46750_RID_Decode(p, n, &d, &ver) == RID_OK) {
        uint8_t out[256];
        size_t outlen = 0;
        CN46750_RID_Encode(&d, out, sizeof(out), &outlen);
    }
    return 0;
}
