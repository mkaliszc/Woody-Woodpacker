# Malformed ELF gallery — error-handling demo

Each file is a deliberately broken 64-bit ELF, named after its malformation.
Running `./woody_woodpacker resources/error/<name>` must **reject it cleanly**
(exit 1, explicit message on stderr) and **never crash** — this is the
"flawless error management, even on twisted/bad usage" the subject requires.

All files are derived from one valid PIE executable with a single targeted
corruption, so each isolates exactly one rejection path.

| File | Malformation | Expected message (stderr), exit 1 |
|------|--------------|-----------------------------------|
| `truncated_too_small`     | file smaller than an ELF header | `parse_elf : invalid file size.` |
| `bad_magic`               | ELF magic bytes clobbered | `load_elf : Not an elf file.` |
| `elf_class_32`            | `EI_CLASS` = ELFCLASS32 | `load_elf : File architecture not suported. x86_64 only.` |
| `wrong_machine`           | `e_machine` ≠ EM_X86_64 | `load_elf : machine not suported. AMD x86_64 only.` |
| `type_relocatable`        | `e_type` = ET_REL (not an executable) | `load_elf : ELF type not supported. Executable files only (ET_EXEC/ET_DYN).` |
| `phoff_out_of_bounds`     | `e_phoff` past end of file | `validate_elf : program header table out of file bounds.` |
| `segment_out_of_bounds`   | a `PT_LOAD` `p_filesz` past end of file | `validate_elf : segment out of file bounds.` |
| `shoff_out_of_bounds`     | `e_shoff` past end of file | `validate_elf : section header table out of file bounds.` |
| `bad_shstrndx`            | `e_shstrndx` ≥ `e_shnum` | `validate_elf : invalid e_shstrndx.` |
| `shstrtab_out_of_bounds`  | section-name string table past end of file | `validate_elf : shstrtab out of file bounds.` |
| `sh_name_out_of_bounds`   | a section `sh_name` past the string table | `validate_elf : sh_name out of shstrtab bounds.` |
| `section_out_of_bounds`   | a section's content past end of file | `validate_elf : section content out of file bounds.` |
| `no_section_headers`      | section header table stripped | `find_text_section : pas de table des sections.` |
| `no_text_section`         | `.text` renamed, so none is found | `find_text_section : section .text introuvable.` |
| `no_executable_segment`   | no `PT_LOAD` carries the `PF_X` flag | `find_exec_segment : no executable PT_LOAD segment found.` |
| `segment_overlap`         | exec segment grown so the stub wouldn't fit before the next one | `check_exec_room : no room for stub, would overlap next segment.` |

## Quick demo

```sh
make
for f in resources/error/*; do
    [ "$f" = resources/error/README.md ] && continue
    printf '\n== %s ==\n' "$(basename "$f")"
    ./woody_woodpacker "$f"; echo "exit $?"
done
```

The headline case is `segment_out_of_bounds`: before the header-range
validation was added it segfaulted the packer — now it is rejected cleanly.
