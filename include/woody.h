# pragma once

# include "../OctoLIB/include/libft.h"

// * included by libft.h
// # include <stdlib.h>
// # include <stdio.h>
// # include <ctype.h>
// # include <unistd.h>
// # include <stdarg.h>
// # include <fcntl.h>
// # include <stdbool.h>

# include <sys/mman.h>
# include <sys/syscall.h>
# include <errno.h>
# include <elf.h>

# define KEY_SIZE 16

typedef struct s_elf_info {
    off_t       size;
    Elf64_Ehdr  *loaded_file;
    Elf64_Addr  binary_entry;
}   t_elf_info;

t_elf_info  *parse_elf(char *file);
void        free_elf_info(t_elf_info *ctx);

unsigned char   *randomize_key(void);
