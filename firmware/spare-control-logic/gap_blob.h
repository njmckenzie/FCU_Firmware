/* EEPROM image for holdings 28408 and 28409.
 *
 * Kept apart from the 40-byte settings blob at 0x00 and the fan-tune
 * blob at 0x40 so an older image still loads those settings. */

#ifndef GAP_BLOB_H
#define GAP_BLOB_H

#define GAP_EE_ADDR  0x58u
#define GAP_MAGIC    0xC8u
#define GAP_VER      1u
#define GAP_LEN      8u

void gap_blob_pack(unsigned char *b, unsigned int open_tf, unsigned int close_tf);

/* Returns 1 and writes the two values when magic, version, and checksum match. */
unsigned char gap_blob_unpack(const unsigned char *b,
                              unsigned int *open_tf, unsigned int *close_tf);

#endif
