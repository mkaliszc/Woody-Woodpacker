# include "woody.h"

int	main(int argc, char **argv) {
    if (argc > 3) {
        printf_fd(2, "[ERROR] main : invalid number of arguments.\n\n");
        ft_printf("Usage : ./woody_woodpacker <binary> [key]\n");
        return(1);
    }

    t_elf_info *ctx = parse_elf(argv[1]);
    if (ctx == NULL) {
        return(1);
    }

    uint32_t key[4];
    if (argc == 3) {
        if (!parse_key(argv[2], key)) {
            free_elf_info(ctx);
            return(1);
        }
    } else {
        if (!randomize_key(key)) {
            free_elf_info(ctx);
            return(1);
        }
    }
    cypher_block(ctx, key);
    free_elf_info(ctx);
	return(0);
}