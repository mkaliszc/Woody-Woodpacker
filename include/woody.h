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

Elf64_Ehdr*  parse_elf(char *file);