# include "woody.h"

static uint32_t F(uint32_t x, uint32_t sum, const uint32_t key[4], uint32_t key_index) {
    return (((x << 4) ^ (x >> 5)) + x) ^ (sum + key[key_index]);
}

void gen_keymask(uint64_t pos, const uint32_t key[4], uint8_t keymask[8]) {
    uint32_t       v0    = (uint32_t)(pos >> 32);
    uint32_t       v1    = (uint32_t)pos;
    uint32_t       sum   = 0;
    const uint32_t delta = 0x9E3779B9;

    for (int i = 0; i < 32; i++) {
        v0  += F(v1, sum, key, sum & 3);
        sum += delta;
        v1  += F(v0, sum, key, (sum >> 11) & 3);
    }

    for (int i = 0; i < 4; i++) {
        keymask[i]     = (v0 >> (i * 8)) & 0xFF;
        keymask[i + 4] = (v1 >> (i * 8)) & 0xFF;
    }
}

void    cipher_zone(uint8_t *ptr, const uint32_t key[4], uint64_t zone_size) {
    if (ptr == NULL) {
        printf_fd(2, "[WARN] cipher_zone : Invalid zone.\n");
        return;
    }
    uint64_t    pos_number = 0;
    uint8_t     keymask[8];

    while (pos_number * 8 < zone_size) {
        uint64_t    offset = pos_number * 8;
        int         n = (zone_size - offset > 8) ? 8 : zone_size - offset;

        gen_keymask(pos_number, key, keymask);
        for (int i = 0; i < n; i++)
            ptr[offset + i] ^= keymask[i];

        pos_number++;
    }
}