# include "woody.h"

Elf64_Ehdr*  load_elf(int fd, off_t size) {
    Elf64_Ehdr  *loaded_file = (Elf64_Ehdr *)mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);

    if (loaded_file == MAP_FAILED) {
        printf_fd(2, "[ERROR] load_elf : mmap failed.\n");
        return(NULL);
    }

    if (ft_memcmp(loaded_file->e_ident, ELFMAG, SELFMAG) != 0) {
        printf_fd(2, "[ERROR] load_elf : Not an elf file.\n");
        munmap(loaded_file, size);
        return(NULL);
    }
    if (loaded_file->e_ident[EI_CLASS] != ELFCLASS64) {
        printf_fd(2, "[ERROR] load_elf : File architecture not suported. x86_64 only.\n");
        munmap(loaded_file, size);
        return(NULL);
    }
    if (loaded_file->e_machine != EM_X86_64) {
        printf_fd(2, "[ERROR] load_elf : machine not suported. AMD x86_64 only.\n");
        munmap(loaded_file, size);
        return(NULL);
    }
    return(loaded_file);
}

t_elf_info  *parse_elf(char *file) {
    off_t       file_size = 0;
    t_elf_info  *returned_value = malloc(sizeof(t_elf_info));

    if (returned_value == NULL) {
        printf_fd(2, "[ERROR] parse_elf : malloc error.\n");
        return(NULL);
    }

    int         fd = open(file, O_RDONLY);
    if (fd < 0) {
        printf_fd(2, "[ERROR] parse_elf : Couldn't open %s.\n", file);
        return(free(returned_value), NULL);
    }

    file_size = lseek(fd, 0, SEEK_END);
    if (file_size < (off_t)sizeof(Elf64_Ehdr)) {
        printf_fd(2, "[ERROR] parse_elf : invalid file size.\n");
        return(close(fd), free(returned_value), NULL);
    }

    returned_value->loaded_file = load_elf(fd, file_size);
    if (returned_value->loaded_file == NULL) {
        return(close(fd), free(returned_value), NULL);
    }
    returned_value->size = file_size;
    returned_value->binary_entry = returned_value->loaded_file->e_entry;
    close(fd);
    return(returned_value);
}