# include "woody.h"

static void print_key(const uint8_t *key) {
    const char *hex = "0123456789abcdef";

    ft_putstr_m("key_value: ");
    for (int i = 0; i < KEY_SIZE; i++) {
        ft_putchar_m(hex[key[i] >> 4]);
        ft_putchar_m(hex[key[i] & 0x0f]);
    }
    ft_putchar_m('\n');
}

static int hex_nibble(char c) {
    if (c >= '0' && c <= '9')
        return (c - '0');
    if (c >= 'a' && c <= 'f')
        return (c - 'a' + 10);
    if (c >= 'A' && c <= 'F')
        return (c - 'A' + 10);
    return (-1);
}

bool    parse_key(const char *arg, uint32_t key[4]) {
    uint8_t bytes[KEY_SIZE];

    if (ft_strlen(arg) != KEY_SIZE * 2) {
        printf_fd(2, "[ERROR] parse_key : key must be exactly %d hex chars.\n",
            KEY_SIZE * 2);
        return (false);
    }
    for (int i = 0; i < KEY_SIZE; i++) {
        int hi = hex_nibble(arg[i * 2]);
        int lo = hex_nibble(arg[i * 2 + 1]);

        if (hi < 0 || lo < 0) {
            printf_fd(2, "[ERROR] parse_key : key must be hexadecimal.\n");
            return (false);
        }
        bytes[i] = (uint8_t)((hi << 4) | lo);
    }
    ft_memcpy(key, bytes, KEY_SIZE);
    return (true);
}

bool    randomize_key(uint32_t key[4]) {
    if (syscall(SYS_getrandom, key, KEY_SIZE, 0) != KEY_SIZE) {
        printf_fd(2, "[ERROR] randomize_key : getrandom failed.\n");
        return (false);
    }
    print_key((const uint8_t *)key);
    return (true);
}
