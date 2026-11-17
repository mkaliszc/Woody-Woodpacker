# include "woody.h"

void    gen_keymask(uint64_t pos, const uint32_t key[4], uint8_t keymask[8]) {
    uint32_t    v0 = (uint32_t)(pos >> 32);
    uint32_t    v1 = (uint32_t)pos;
    
}

void    cipher_zone(uint8_t *ptr, const uint32_t key[4], int zone_size) {
    if (ptr == NULL) {
        printf_fd(2, "[INFO] cypher_zone : Invalid zone.\n");
        return;
    }
    uint64_t    pos_number = 0;
    uint8_t     keymask[8];

    while (pos_number * 8 < zone_size) {
        int     offset = pos_number * 8;
        int     n = (zone_size - offset > 8) ? 8 : zone_size - offset;

        gen_keymask(pos_number, key, keymask);
        for (int i = 0; i < n; i++)
            ptr[offset + i] ^= keymask[i];

        pos_number++;
    }
}