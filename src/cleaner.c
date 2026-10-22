# include "woody.h"

void    free_elf_info(t_elf_info *ctx) {
    if (ctx) {
        munmap(ctx->loaded_file, ctx->size);
        free(ctx);
    }
}