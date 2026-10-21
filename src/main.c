# include "woody.h"

int	main(int argc, char **argv) {
    if (argc != 2) {
        printf_fd(2, "[ERROR] main : invalid number of arguments.\n\n");
        ft_printf("Usage : ./woody_woodpacker <binary> \n");
    }
    parse_elf(argv[1]);
	return(0);
}