# Woody Woodpacker

A minimal **ELF x86-64 packer**. It takes a 64-bit executable, encrypts its
`.text` section, injects a small self-decrypting stub, and redirects the entry
point to that stub. At launch the stub prints a `....WOODY....` banner, decrypts
`.text` in place, restores the original page permissions, and jumps to the
program's original entry point — so the packed binary behaves exactly like the
original (same output, same exit code, `argc`/`argv` preserved).

## Build

```sh
make
```

This clones/updates `OctoLIB` (the project's libft), assembles the stub
(`nasm -f bin`) into an embeddable header, and produces the `woody_woodpacker`
binary.

Other targets: `make clean`, `make fclean`, `make re`.

## Usage

```sh
./woody_woodpacker <binary> [key]
```

- `<binary>` — a 64-bit ELF executable to pack.
- `[key]` — optional 128-bit key as **32 hex characters**. If omitted, a random
  key is generated (via `getrandom`) and printed as `key_value: <32 hex>`.

The packed output is always written to `./woody` (mode `0755`).

```sh
# pack with a random key
./woody_woodpacker /bin/some_exe
# -> key_value: 1a2b3c...   (note this down)
./woody                     # runs the original, preceded by the WOODY banner

# pack with a chosen key
./woody_woodpacker /bin/some_exe 11223344556677889900aabbccddeeff
```

## How it works

| Stage | File | Role |
|-------|------|------|
| Parsing | `src/parsing.c` | `mmap` the target, check magic / `ELFCLASS64` / `EM_X86_64`, bounds-validate the headers. |
| Cipher | `src/cipher.c` | CTR mode over XTEA (32 rounds, delta `0x9E3779B9`); byte-for-byte identical to the stub's decryptor. |
| Key | `src/key_utils.c` | Parse a 32-hex key or generate a random one. |
| Injection | `src/injection.c` | Locate the executable `PT_LOAD` and the `.text` section, insert a page-aligned gap, splice in the stub, encrypt `.text`, and patch the ELF/program/section headers. |
| Stub | `src/stub.s` | Position-independent payload (assembled to a flat binary): banner, ASLR-slide computation, `mprotect` → decrypt → restore → jump to the original entry. |

The stub's last 48 bytes are a patch map filled in at injection time:
`stub_vaddr | vaddr_zone | taille_zone | binary_entry | xtea_key`.

## Scope & limitations

- 64-bit (`ELFCLASS64`, `EM_X86_64`) executables only; 32-bit and non-x86-64 are rejected.
- The target must keep its section headers and a `.text` section.
- The stub is appended inside the executable segment, so a binary whose
  executable segment has no virtual-address headroom before the next segment is
  refused rather than corrupted (e.g. some system binaries like `/bin/ls`).

## Tree

```
.
├── Makefile
├── README.md
├── src/
│   ├── main.c             CLI, output writing
│   ├── parsing.c          ELF parsing + bounds validation
│   ├── injection.c        segment/section location, stub injection, header patching
│   ├── cipher.c           CTR + XTEA keystream
│   ├── key_utils.c        key parse / random / print
│   ├── cleaner.c          resource cleanup
│   └── stub.s             injected self-decrypting payload (x86-64 asm)
├── include/
│   ├── woody.h
│   └── stub.h             generated from stub.s by the Makefile
├── resources/
│   ├── sample.c
│   ├── sample, sample64   example targets
│   └── error/             malformed ELFs for the error-handling demo (+ README)
└── OctoLIB/               libft, fetched and built by the Makefile
```
