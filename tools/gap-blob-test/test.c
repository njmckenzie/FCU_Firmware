/* Host check of the 28408/28409 EEPROM image. No board and no flash. */

#include <stdio.h>
#include "gap_blob.h"

static int g_fail;

static void expect_eq(const char *name, unsigned int got, unsigned int want)
{
    if (got != want) {
        printf("FAIL %s: got %u want %u\n", name, got, want);
        g_fail = 1;
    }
}

int main(void)
{
    unsigned char blob[GAP_LEN];
    unsigned char ee[256];
    unsigned int open_tf;
    unsigned int close_tf;
    unsigned int i;

    /* Defaults used when no saved blob is present. */
    open_tf = 5u;
    close_tf = 3u;
    gap_blob_pack(blob, open_tf, close_tf);
    open_tf = 0u;
    close_tf = 0u;
    if (gap_blob_unpack(blob, &open_tf, &close_tf) == 0u) {
        printf("FAIL defaults unpack\n");
        return 1;
    }
    expect_eq("default open", open_tf, 5u);
    expect_eq("default close", close_tf, 3u);

    /* A write survives a simulated power cycle: pack, store, clear RAM, load. */
    gap_blob_pack(blob, 2u, 1u);
    for (i = 0u; i < GAP_LEN; i++) {
        ee[GAP_EE_ADDR + i] = blob[i];
    }
    open_tf = 5u;
    close_tf = 3u;
    for (i = 0u; i < GAP_LEN; i++) {
        blob[i] = ee[GAP_EE_ADDR + i];
    }
    if (gap_blob_unpack(blob, &open_tf, &close_tf) == 0u) {
        printf("FAIL saved unpack\n");
        return 1;
    }
    expect_eq("saved open", open_tf, 2u);
    expect_eq("saved close", close_tf, 1u);

    /* Blank EEPROM and a bad checksum leave the caller's values alone. */
    for (i = 0u; i < GAP_LEN; i++) {
        blob[i] = 0xFFu;
    }
    open_tf = 5u;
    close_tf = 3u;
    if (gap_blob_unpack(blob, &open_tf, &close_tf) != 0u) {
        printf("FAIL blank EEPROM accepted\n");
        g_fail = 1;
    }
    expect_eq("blank open stays default", open_tf, 5u);
    expect_eq("blank close stays default", close_tf, 3u);

    gap_blob_pack(blob, 7u, 4u);
    blob[6] = (unsigned char)(blob[6] ^ 0x01u);
    open_tf = 5u;
    close_tf = 3u;
    if (gap_blob_unpack(blob, &open_tf, &close_tf) != 0u) {
        printf("FAIL bad checksum accepted\n");
        g_fail = 1;
    }
    expect_eq("bad sum open stays default", open_tf, 5u);
    expect_eq("bad sum close stays default", close_tf, 3u);

    /* Full 16-bit values round-trip. Writes are not range-limited today. */
    gap_blob_pack(blob, 0xABCDu, 0x1234u);
    open_tf = 0u;
    close_tf = 0u;
    if (gap_blob_unpack(blob, &open_tf, &close_tf) == 0u) {
        printf("FAIL wide unpack\n");
        return 1;
    }
    expect_eq("wide open", open_tf, 0xABCDu);
    expect_eq("wide close", close_tf, 0x1234u);

    if (GAP_EE_ADDR < 0x58u) {
        printf("FAIL blob overlaps earlier EEPROM images\n");
        g_fail = 1;
    }

    if (g_fail != 0) {
        return 1;
    }
    printf("gap blob tests passed\n");
    return 0;
}
