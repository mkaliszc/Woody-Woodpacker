#include "libft.h"
# include "woody.h"
#include <elf.h>

Elf64_Ehdr*  load_elf(int fd, size_t size) {
    Elf64_Ehdr  *loaded_file = (Elf64_Ehdr *)mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);

    if (loaded_file == MAP_FAILED) {
        return(NULL);
    }

    if (ft_memcmp(loaded_file->e_ident, ELFMAG, SELFMAG) != 0) {
        printf_fd(2, "[ERROR] load_elf : Not an elf file.\n");
        return(NULL); // TODO : unmap ?
    }
    return(loaded_file);
}

Elf64_Ehdr*  parse_elf(char *file) {
    int     fd = open(file, O_RDONLY);
    size_t  file_size;

    if (fd < 0) {
        printf_fd(2, "[ERROR] parse_elf : Couldn't open %s.\n", file);
        exit(1);
    }

    file_size = lseek(fd, 0, SEEK_END);
    if (file_size < sizeof(Elf64_Ehdr)) {
        printf_fd(2, "[ERROR] parse_elf : invalid file size.\n");
        close(fd);
        exit(1);
    }
    return(load_elf(fd, file_size));
}