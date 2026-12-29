// Known-answer functional checks of the library (normal flags). Prints "PASS name" / "FAIL name".
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "mav2odid.h"
#include "opendroneidcn.h"

static int failed;
#define CHECK(name, cond) do { if (cond) printf("PASS %s\n", name); else { printf("FAIL %s\n", name); failed++; } } while (0)

int main(void)
{
    /* Basic ID: encoded bytes are a known answer, and decode returns the input */
    ODID_BasicID_data b, b2;
    ODID_BasicID_encoded be;
    odid_initBasicIDData(&b);
    b.UAType = ODID_UATYPE_HELICOPTER_OR_MULTIROTOR;
    b.IDType = ODID_IDTYPE_SERIAL_NUMBER;
    strcpy(b.UASID, "112624150A90E3AE1EC0");
    CHECK("basicid_encode_ok", encodeBasicIDMessage(&be, &b) == ODID_SUCCESS);
    const uint8_t *raw = (const uint8_t *)&be;
    CHECK("basicid_header", raw[0] == ((ODID_MESSAGETYPE_BASIC_ID << 4) | ODID_PROTOCOL_VERSION) && raw[1] == 0x12);
    CHECK("basicid_uasid_bytes", memcmp(&raw[2], "112624150A90E3AE1EC0", 20) == 0);
    CHECK("basicid_decode_ok", decodeBasicIDMessage(&b2, &be) == ODID_SUCCESS);
    CHECK("basicid_roundtrip", b2.UAType == b.UAType && b2.IDType == b.IDType && strcmp(b2.UASID, b.UASID) == 0);

    /* Location */
    ODID_Location_data l, l2;
    ODID_Location_encoded le;
    odid_initLocationData(&l);
    l.Status = ODID_STATUS_AIRBORNE;
    l.Latitude = 45.5;
    l.Longitude = -122.25;
    l.AltitudeGeo = 100.0f;
    l.SpeedHorizontal = 10.0f;
    l.Direction = 90.0f;
    CHECK("location_encode_ok", encodeLocationMessage(&le, &l) == ODID_SUCCESS);
    CHECK("location_decode_ok", decodeLocationMessage(&l2, &le) == ODID_SUCCESS);
    CHECK("location_lat", fabs(l2.Latitude - 45.5) < 1e-5);
    CHECK("location_lon", fabs(l2.Longitude + 122.25) < 1e-5);
    CHECK("location_alt", fabs(l2.AltitudeGeo - 100.0f) < 0.6f);
    CHECK("location_speed", fabs(l2.SpeedHorizontal - 10.0f) < 0.3f);
    CHECK("location_dir", fabs(l2.Direction - 90.0f) < 1.1f);

    /* Message pack through NAN action frame */
    ODID_UAS_Data u, r;
    odid_initUasData(&u);
    u.BasicID[0] = b; u.BasicIDValid[0] = 1;
    u.Location = l; u.LocationValid = 1;
    char mac[6] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66}, rmac[6];
    uint8_t buf[512];
    int n = odid_wifi_build_message_pack_nan_action_frame(&u, mac, 7, buf, sizeof(buf));
    CHECK("nan_build_positive", n > 0);
    odid_initUasData(&r);
    CHECK("nan_receive_ok", odid_wifi_receive_message_pack_nan_action_frame(&r, rmac, buf, (size_t)n) == 0);
    CHECK("nan_mac", memcmp(rmac, mac, 6) == 0);
    CHECK("nan_basicid_valid", r.BasicIDValid[0] == 1 && strcmp(r.BasicID[0].UASID, b.UASID) == 0);
    CHECK("nan_location_valid", r.LocationValid == 1 && fabs(r.Location.Latitude - 45.5) < 1e-5);
    CHECK("nan_truncated_rejected", odid_wifi_receive_message_pack_nan_action_frame(&r, rmac, buf, (size_t)n - 8) != 0);

    /* Garbage pack rejected */
    uint8_t junk[4] = {0xff, 0xff, 0xff, 0xff};
    CHECK("pack_junk_rejected", odid_message_process_pack(&r, junk, sizeof(junk)) < 0);

    /* mav2odid: BasicID conversion */
    mav2odid_t m2o;
    mavlink_open_drone_id_basic_id_t mb;
    memset(&mb, 0, sizeof(mb));
    mb.id_type = MAV_ODID_ID_TYPE_SERIAL_NUMBER;
    mb.ua_type = MAV_ODID_UA_TYPE_HELICOPTER_OR_MULTIROTOR;
    memcpy(mb.uas_id, "ABCDEFGHIJ0123456789", 20);
    CHECK("m2o_init", m2o_init(&m2o) == ODID_SUCCESS);
    CHECK("m2o_basicid", m2o_basicId(&m2o, &mb) == ODID_SUCCESS);
    CHECK("m2o_basicid_encoded", m2o.basicIDEncValid[0] == 1 && memcmp(&m2o.basicIdEnc[0].UASID, "ABCDEFGHIJ0123456789", 20) == 0);

    /* GB 46750 encode/decode */
    DroneRIDData_t d, d2;
    memset(&d, 0, sizeof(d));
    strcpy(d.sn, "SN1234567890");
    strcpy(d.uin, "UIN12345");
    d.drone_class = (DroneClass_t)1;
    d.gcs_pos_type = (PositionType_t)0;
    d.drone_lon = 116.397;
    d.drone_lat = 39.908;
    d.gcs_lon = 116.39;
    d.gcs_lat = 39.9;
    d.ground_speed = 12.5f;
    d.track_angle = 180.0f;
    d.drone_alt = 120.0f;
    d.op_status = (OperationStatus_t)1;
    d.coord_system = (CoordSystem_t)0;
    d.timestamp_ms = 1700000000000ULL;
    uint8_t cb[256];
    size_t cl = 0;
    uint8_t ver = 0;
    RID_Status_t es = CN46750_RID_Encode(&d, cb, sizeof(cb), &cl);
    CHECK("cn_encode_ok", es == RID_OK && cl > 0);
    memset(&d2, 0, sizeof(d2));
    CHECK("cn_decode_ok", CN46750_RID_Decode(cb, cl, &d2, &ver) == RID_OK);
    CHECK("cn_sn", strcmp(d2.sn, "SN1234567890") == 0);
    CHECK("cn_lon", fabs(d2.drone_lon - 116.397) < 1e-4);
    CHECK("cn_lat", fabs(d2.drone_lat - 39.908) < 1e-4);
    CHECK("cn_speed", fabs(d2.ground_speed - 12.5f) < 0.2f);
    CHECK("cn_truncated_rejected", CN46750_RID_Decode(cb, 3, &d2, &ver) != RID_OK);

    printf("DONE failed=%d\n", failed);
    return failed ? 1 : 0;
}
