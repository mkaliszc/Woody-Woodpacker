# include "woody.h"

static bool in_file(uint64_t off, uint64_t len, off_t size) {
    if (off > (uint64_t)size)
        return (false);
    if (len > (uint64_t)size - off)
        return (false);
    return (true);
}

static bool validate_elf(Elf64_Ehdr *ehdr, off_t size) {
    Elf64_Phdr  *phdr;
    Elf64_Shdr  *shdr;
    Elf64_Shdr  *strsh;
    uint16_t    i;

    if (ehdr->e_phnum != 0
        && !in_file(ehdr->e_phoff, (uint64_t)ehdr->e_phnum * sizeof(Elf64_Phdr), size)) {
        printf_fd(2, "[ERROR] validate_elf : program header table out of file bounds.\n");
        return (false);
    }
    phdr = (Elf64_Phdr *)((uint8_t *)ehdr + ehdr->e_phoff);
    i = 0;
    while (i < ehdr->e_phnum) {
        if (!in_file(phdr[i].p_offset, phdr[i].p_filesz, size)) {
            printf_fd(2, "[ERROR] validate_elf : segment out of file bounds.\n");
            return (false);
        }
        i++;
    }
    if (ehdr->e_shnum == 0)
        return (true);
    if (!in_file(ehdr->e_shoff, (uint64_t)ehdr->e_shnum * sizeof(Elf64_Shdr), size)) {
        printf_fd(2, "[ERROR] validate_elf : section header table out of file bounds.\n");
        return (false);
    }
    if (ehdr->e_shstrndx >= ehdr->e_shnum) {
        printf_fd(2, "[ERROR] validate_elf : invalid e_shstrndx.\n");
        return (false);
    }
    shdr = (Elf64_Shdr *)((uint8_t *)ehdr + ehdr->e_shoff);
    strsh = &shdr[ehdr->e_shstrndx];
    if (!in_file(strsh->sh_offset, strsh->sh_size, size)) {
        printf_fd(2, "[ERROR] validate_elf : shstrtab out of file bounds.\n");
        return (false);
    }
    i = 0;
    while (i < ehdr->e_shnum)
    {
        if (shdr[i].sh_name >= strsh->sh_size) {
            printf_fd(2, "[ERROR] validate_elf : sh_name out of shstrtab bounds.\n");
            return (false);
        }
        if (shdr[i].sh_type != SHT_NOBITS
            && !in_file(shdr[i].sh_offset, shdr[i].sh_size, size)) {
            printf_fd(2, "[ERROR] validate_elf : section content out of file bounds.\n");
            return (false);
        }
        i++;
    }
    return (true);
}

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
    if (loaded_file->e_type != ET_EXEC && loaded_file->e_type != ET_DYN) {
        printf_fd(2, "[ERROR] load_elf : ELF type not supported. Executable files only (ET_EXEC/ET_DYN).\n");
        munmap(loaded_file, size);
        return(NULL);
    }
    if (!validate_elf(loaded_file, size)) {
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