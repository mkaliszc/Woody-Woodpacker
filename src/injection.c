# include "woody.h"
# include "stub.h"


static int  find_exec_segment(t_elf_info *elf, t_inject_ctx *ctx)
{
    Elf64_Phdr  *phdr;
    uint16_t    i;

    phdr = (Elf64_Phdr *)((uint8_t *)elf->loaded_file + elf->loaded_file->e_phoff);
    i = 0;
    while (i < elf->loaded_file->e_phnum)
    {
        if (phdr[i].p_type == PT_LOAD && (phdr[i].p_flags & PF_X) != 0) {
            ctx->target_idx = i;
            ctx->inj_offset = phdr[i].p_offset + phdr[i].p_filesz;
            ctx->new_entry = phdr[i].p_vaddr + phdr[i].p_filesz;
            return (0);
        }
        i++;
    }
    printf_fd(2, "[ERROR] find_exec_segment : no executable PT_LOAD segment found.\n");
    return (-1);
}

static int  check_exec_room(t_elf_info *elf, t_inject_ctx *ctx)
{
    Elf64_Phdr  *phdr;
    uint64_t    target_vaddr;
    uint64_t    seg_end;
    uint64_t    next_vaddr;
    bool        has_next;
    uint16_t    i;

    phdr = (Elf64_Phdr *)((uint8_t *)elf->loaded_file + elf->loaded_file->e_phoff);
    target_vaddr = phdr[ctx->target_idx].p_vaddr;
    seg_end = target_vaddr + phdr[ctx->target_idx].p_memsz + ctx->stub_size;
    has_next = false;
    next_vaddr = 0;
    i = 0;
    while (i < elf->loaded_file->e_phnum)
    {
        if (phdr[i].p_type == PT_LOAD && phdr[i].p_vaddr > target_vaddr
            && (!has_next || phdr[i].p_vaddr < next_vaddr)) {
            next_vaddr = phdr[i].p_vaddr;
            has_next = true;
        }
        i++;
    }
    if (has_next && seg_end > next_vaddr) {
        printf_fd(2, "[ERROR] check_exec_room : no room for stub, would overlap next segment.\n");
        return (-1);
    }
    return (0);
}

static int  find_text_section(t_elf_info *elf, t_inject_ctx *ctx)
{
    Elf64_Ehdr  *ehdr;
    Elf64_Shdr  *shdr;
    const char  *shstrtab;
    uint16_t    i;

    ehdr = elf->loaded_file;
    if (ehdr->e_shoff == 0 || ehdr->e_shnum == 0) {
        printf_fd(2, "[ERROR] find_text_section : pas de table des sections.\n");
        return (-1);
    }
    shdr = (Elf64_Shdr *)((uint8_t *)ehdr + ehdr->e_shoff);
    shstrtab = (const char *)ehdr + shdr[ehdr->e_shstrndx].sh_offset;
    i = 0;
    while (i < ehdr->e_shnum)
    {
        if (ft_strncmp(shstrtab + shdr[i].sh_name, ".text", 6) == 0) {
            ctx->text_off = shdr[i].sh_offset;
            ctx->text_vaddr = shdr[i].sh_addr;
            ctx->text_size = shdr[i].sh_size;
            return (0);
        }
        i++;
    }
    printf_fd(2, "[ERROR] find_text_section : section .text introuvable.\n");
    return (-1);
}

static void patch_stub_map(uint8_t *stub, t_elf_info *elf, t_inject_ctx *ctx, const uint32_t key[4])
{
    uint8_t     *map;
    uint64_t    values[4];

    map = stub + ctx->stub_size - 48;
    values[0] = ctx->new_entry;         // stub_vaddr  (vaddr-link de _start)
    values[1] = ctx->text_vaddr;        // vaddr_zone  (.text)
    values[2] = ctx->text_size;         // taille_zone (.text)
    values[3] = elf->binary_entry;      // binary_entry (e_entry original)
    ft_memcpy(map, values, sizeof(values));     // 32 octets (4 x uint64)
    ft_memcpy(map + 32, key, KEY_SIZE);         // xtea_key (16 octets)
}

static void patch_headers(uint8_t *out_buf, t_inject_ctx *ctx, uint64_t gap)
{
    Elf64_Ehdr  *ehdr;
    Elf64_Phdr  *phdr;
    Elf64_Shdr  *shdr;
    uint16_t    i;

    ehdr = (Elf64_Ehdr *)out_buf;
    phdr = (Elf64_Phdr *)(out_buf + ehdr->e_phoff);

    ehdr->e_entry = ctx->new_entry;
    // e_shoff et les segments suivants sont decales du trou REEL insere (gap),
    // multiple de la page : preserve p_vaddr ≡ p_offset (mod page) exige par le noyau.
    if (ehdr->e_shoff >= ctx->inj_offset)
        ehdr->e_shoff = ehdr->e_shoff + gap;
    i = 0;
    while (i < ehdr->e_phnum)
    {
        if (i == ctx->target_idx) {
            // le segment cible n'absorbe que le stub (empreinte vaddr minimale)
            phdr[i].p_filesz = phdr[i].p_filesz + ctx->stub_size;
            phdr[i].p_memsz = phdr[i].p_memsz + ctx->stub_size;
        } else if ( phdr[i].p_offset >= ctx->inj_offset) {
            phdr[i].p_offset = phdr[i].p_offset + gap;
        }
        i++;
    }
    // Relocalise la table des sections : le contenu de chaque section placee
    // apres le point d'injection a glisse de `gap` dans le buffer, donc son
    // sh_offset doit suivre. Sinon la table pointe sur des offsets pre-gap
    // (table stale) -> readelf perd le mapping section<->segment et re-packer
    // un woody echoue (.text introuvable). e_shoff a deja ete decale ci-dessus,
    // donc out_buf + e_shoff designe bien l'emplacement reel de la table.
    if (ehdr->e_shnum != 0)
    {
        shdr = (Elf64_Shdr *)(out_buf + ehdr->e_shoff);
        i = 0;
        while (i < ehdr->e_shnum)
        {
            if (shdr[i].sh_offset >= ctx->inj_offset)
                shdr[i].sh_offset = shdr[i].sh_offset + gap;
            i++;
        }
    }
}

int build_woody_buffer(t_elf_info *elf, const uint32_t key[4],
            uint8_t **out_buffer, size_t *out_size)
{
    t_inject_ctx    ctx;
    uint64_t        gap;

    ctx.stub_size = g_stub_size;
    if (find_exec_segment(elf, &ctx) < 0)
        return (-1);
    if (check_exec_room(elf, &ctx) < 0)
        return (-1);
    if (find_text_section(elf, &ctx) < 0)
        return (-1);

    // On insere un trou page-aligne (et non stub_size brut) pour conserver
    // l'alignement p_vaddr ≡ p_offset (mod 0x1000) des segments qui suivent.
    gap = (ctx.stub_size + 0xFFF) & ~(uint64_t)0xFFF;

    *out_size = elf->size + gap;
    *out_buffer = malloc(*out_size);
    if (*out_buffer == NULL) {
        printf_fd(2, "[ERROR] build_woody_buffer : malloc failed.\n");
        return (-1);
    }

    ft_memcpy(*out_buffer, elf->loaded_file, ctx.inj_offset);
    ft_memcpy(*out_buffer + ctx.inj_offset, g_stub, ctx.stub_size);
    ft_memset(*out_buffer + ctx.inj_offset + ctx.stub_size, 0, gap - ctx.stub_size);
    ft_memcpy(*out_buffer + ctx.inj_offset + gap, (uint8_t *)elf->loaded_file + ctx.inj_offset, elf->size - ctx.inj_offset);

    cipher_zone(*out_buffer + ctx.text_off, key, ctx.text_size);

    patch_headers(*out_buffer, &ctx, gap);
    patch_stub_map(*out_buffer + ctx.inj_offset, elf, &ctx, key);

    return (0);
}
