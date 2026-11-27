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
# include <stdint.h>

# define KEY_SIZE 16

typedef struct s_elf_info {
    off_t       size;
    Elf64_Ehdr  *loaded_file;
    Elf64_Addr  binary_entry;
}   t_elf_info;

typedef struct s_inject_ctx
{
    int         target_idx;     // Index du segment PT_LOAD exécutable
    uint64_t    inj_offset;     // Offset fichier où insérer le stub
    uint64_t    new_entry;      // Nouvelle adresse virtuelle (e_entry)
    size_t      stub_size;      // Taille du stub à injecter
    uint64_t    text_off;       // .text : offset fichier (zone à chiffrer)
    uint64_t    text_vaddr;     // .text : vaddr-link (-> vaddr_zone du stub)
    uint64_t    text_size;      // .text : taille en octets (-> taille_zone)
}   t_inject_ctx;

t_elf_info  *parse_elf(char *file);
void        free_elf_info(t_elf_info *ctx);

bool        parse_key(const char *arg, uint32_t key[4]);
bool        randomize_key(uint32_t key[4]);
void        print_key(const uint32_t key[4]);

void        gen_keymask(uint64_t pos, const uint32_t key[4], uint8_t keymask[8]);
void        cipher_zone(uint8_t *ptr, const uint32_t key[4], uint64_t zone_size);

int         build_woody_buffer(t_elf_info *elf, const uint32_t key[4], uint8_t **out_buffer, size_t *out_size);

