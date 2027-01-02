#include "gap_blob.h"

static unsigned int gap_blob_sum(const unsigned char *b)
{
    unsigned int sum;
    unsigned char i;

    sum = 0u;
    for (i = 0u; i < 6u; i++) {
        sum = (unsigned int)(sum + b[i]);
    }
    return sum;
}

void gap_blob_pack(unsigned char *b, unsigned int open_tf, unsigned int close_tf)
{
    unsigned char i;
    unsigned int sum;

    for (i = 0u; i < GAP_LEN; i++) {
        b[i] = 0u;
    }
    b[0] = GAP_MAGIC;
    b[1] = GAP_VER;
    b[2] = (unsigned char)(open_tf & 0xFFu);
    b[3] = (unsigned char)(open_tf >> 8);
    b[4] = (unsigned char)(close_tf & 0xFFu);
    b[5] = (unsigned char)(close_tf >> 8);
    sum = gap_blob_sum(b);
    b[6] = (unsigned char)(sum & 0xFFu);
    b[7] = (unsigned char)(sum >> 8);
}

unsigned char gap_blob_unpack(const unsigned char *b,
                              unsigned int *open_tf, unsigned int *close_tf)
{
    unsigned int sum;
    unsigned int got;

    if (b[0] != GAP_MAGIC || b[1] != GAP_VER) {
        return 0u;
    }
    sum = gap_blob_sum(b);
    got = (unsigned int)b[6] | ((unsigned int)b[7] << 8);
    if (sum != got) {
        return 0u;
    }
    *open_tf = (unsigned int)b[2] | ((unsigned int)b[3] << 8);
    *close_tf = (unsigned int)b[4] | ((unsigned int)b[5] << 8);
    return 1u;
}
