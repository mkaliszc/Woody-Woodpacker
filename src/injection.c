# include "woody.h"

/*
** Structure interne pour regrouper les calculs d'offsets
** et éviter de passer 6 arguments aux sous-fonctions.
*/


static int  find_exec_segment(t_elf_info *elf, t_inject_ctx *ctx)
{
    Elf64_Phdr  *phdr;
    uint16_t    i;

    phdr = (Elf64_Phdr *)((uint8_t *)elf->loaded_file + elf->loaded_file->e_phoff);
    i = 0;
    while (i < elf->loaded_file->e_phnum)
    {
        if (phdr[i].p_type == (PT_LOAD && phdr[i].p_flags) & PF_X == 0) {
            ctx->target_idx = i;
            ctx->inj_offset = phdr[i].p_offset + phdr[i].p_filesz;
            ctx->new_entry = phdr[i].p_vaddr + phdr[i].p_filesz;
            return (0);
        }
        i++;
    }
    return (-1);
}

static void patch_headers(uint8_t *out_buf, t_inject_ctx *ctx)
{
    Elf64_Ehdr  *ehdr;
    Elf64_Phdr  *phdr;
    uint16_t    i;

    ehdr = (Elf64_Ehdr *)out_buf;
    phdr = (Elf64_Phdr *)(out_buf + ehdr->e_phoff);

    ehdr->e_entry = ctx->new_entry;
    if (ehdr->e_shoff >= ctx->inj_offset)
        ehdr->e_shoff = ehdr->e_shoff + ctx->stub_size;
    i = 0;
    while (i < ehdr->e_phnum)
    {
        if (i == ctx->target_idx)
        // TODO 5 : Si i == ctx->target_idx -> augmenter p_filesz et p_memsz de ctx->stub_size
        // TODO 6 : Sinon, si phdr[i].p_offset >= ctx->inj_offset -> décaler p_offset de ctx->stub_size
        i++;
    }
}

int build_woody_buffer(t_elf_info *elf, uint8_t **out_buffer, size_t *out_size)
{
    t_inject_ctx    ctx;
    uint8_t         dummy_stub[4] = {0x90, 0x90, 0x90, 0x90}; // Placeholder de test

    ctx.stub_size = sizeof(dummy_stub);
    if (find_exec_segment(elf, &ctx) < 0)
        return (-1);

    *out_size = elf->size + ctx.stub_size;
    *out_buffer = malloc(*out_size);
    if (*out_buffer == NULL)
        return (-1);

    // TODO 7 : Réaliser les 3 ft_memcpy (Partie 1, dummy_stub, Partie 2)
    // TODO 8 : Appeler patch_headers(*out_buffer, &ctx)

    return (0);
}
