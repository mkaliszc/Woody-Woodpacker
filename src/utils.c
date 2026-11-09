# include "woody.h"

/*
** print_key : key_value display (§6 of the spec).
**
** The key is a byte array, never a number : we print byte[0] first and emit
** exactly 2 hex chars per byte, so the output is always 32 chars for a 128-bit
** key (ft_printf's %x would drop leading zeros of a byte like 0x07). Byte order
** and lowercase are a free-but-consistent choice : raw-array order, defensible.
*/
static void print_key(const unsigned char *key) {
    const char *hex = "0123456789abcdef";

    ft_putstr_m("key_value: ");
    for (int i = 0; i < KEY_SIZE; i++) {
        ft_putchar_m(hex[key[i] >> 4]);
        ft_putchar_m(hex[key[i] & 0x0f]);
    }
    ft_putchar_m('\n');
}

/*
** randomize_key : draws the 16-byte key from the kernel CSPRNG (§4).
**
** getrandom is reached through syscall() (authorized), not the libc wrapper.
** flags = 0 draws from the urandom pool. For a buffer <= 256 bytes it returns
** all 16 bytes or -1, so a single "!= KEY_SIZE" check covers every failure.
** Returns a malloc'd 16-byte buffer (owned by the caller) or NULL on error.
*/
unsigned char   *randomize_key(void) {
    unsigned char *key = malloc(KEY_SIZE);

    if (key == NULL) {
        printf_fd(2, "[ERROR] randomize_key : allocation failed.\n");
        return (NULL);
    }
    if (syscall(SYS_getrandom, key, KEY_SIZE, 0) != KEY_SIZE) {
        printf_fd(2, "[ERROR] randomize_key : getrandom failed.\n");
        free(key);
        return (NULL);
    }
    print_key(key);
    return (key);
}
