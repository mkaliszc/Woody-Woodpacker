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
        // TODO 1 : Vérifier si phdr[i] est de type PT_LOAD et possède le flag PF_X
        if (phdr[i].p_type == PT_LOAD && phdr[i].p_flags & PF_X == 0) {
            
        }
        // TODO 2 : Si trouvé, sauvegarder i, calculer inj_offset (p_offset + p_filesz)
        //          et new_entry (p_vaddr + p_filesz), puis retourner 0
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

    // TODO 3 : Mettre à jour ehdr->e_entry avec ctx->new_entry
    // TODO 4 : Si ehdr->e_shoff >= ctx->inj_offset, ajouter ctx->stub_size à ehdr->e_shoff
    //          (indispensable pour que readelf/objdump lisent encore les sections)

    i = 0;
    while (i < ehdr->e_phnum)
    {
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
