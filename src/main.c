# include "woody.h"

int	main(int argc, char **argv) {
    if (argc > 3) {
        printf_fd(2, "[ERROR] main : invalid number of arguments.\n\n");
        ft_printf("Usage : ./woody_woodpacker <binary> [key]\n");
        return(1);
    }

    unsigned char *key = NULL;
    t_elf_info *ctx = parse_elf(argv[1]);
    if (ctx == NULL) {
        return(1);
    }

    if (argc == 2) {
        key = randomize_key();
        if (key == NULL) {
            free_elf_info(ctx);
            return(1);
        }
    }
    free(key);
    free_elf_info(ctx);
	return(0);
}