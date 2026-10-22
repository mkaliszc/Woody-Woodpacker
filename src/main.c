# include "woody.h"

int	main(int argc, char **argv) {
    if (argc != 2) {
        printf_fd(2, "[ERROR] main : invalid number of arguments.\n\n");
        ft_printf("Usage : ./woody_woodpacker <binary> \n");
        return(1);
    }
    
    t_elf_info *ctx = parse_elf(argv[1]);
    if (ctx == NULL) {
        return(1);
    }

    free_elf_info(ctx);
	return(0);
}