NOTE hijack                          Extension du LOAD
───────────────────────────          ───────────────────────────
Tu REUTILISES l'entree PT_NOTE       Tu REUTILISES un LOAD existant
de la PHT, reecrite en PT_LOAD       (le plus haut en vaddr)

Tu FABRIQUES un mapping neuf :       Tu ETIRES un mapping valide :
  p_vaddr a choisir                    p_filesz / p_memsz a agrandir
  + congruence vaddr=offset (mod align)  jusqu'a englober le stub

Point dur : inventer une vaddr       Point dur : englober la SHT dans
libre et congruente                  le segment sans deborder le suivant