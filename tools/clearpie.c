/* clearpie: clear the DF_1_PIE bit in DT_FLAGS_1 of an ELF file.
 *
 * glibc >= 2.29 refuses to dlopen() executables: both PIE (DF_1_PIE)
 * and non-PIE (ET_EXEC) ones. Applauncherd boosters load boosted
 * applications with dlopen() and jump to the exported main(), so a
 * boostable application must be built as a position independent
 * executable (-pie -rdynamic, see the qt6-boostable pkg-config) and
 * then have the DF_1_PIE flag cleared from its DT_FLAGS_1 section.
 *
 * The flag only exists to make dlopen() reject the file: the kernel
 * and the dynamic loader ignore it, so the binary remains a fully
 * valid position independent executable for direct launching.
 *
 * (SailfishOS solves the same problem by carrying a glibc patch that
 * reverts the dlopen refusal: 0009-Revert-elf-Refuse-to-dlopen-PIE-
 * objects-BZ-24323.patch.)
 *
 * Usage: clearpie <elf-file>
 */
#include <elf.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s <elf-file>\n", argv[0]);
        return 1;
    }

    int fd = open(argv[1], O_RDWR);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    struct stat st;
    if (fstat(fd, &st) != 0) {
        perror("fstat");
        return 1;
    }

    size_t size = (size_t)st.st_size;
    unsigned char *map = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (map == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    Elf64_Ehdr *eh = (Elf64_Ehdr *)map;
    if (memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0 || eh->e_ident[EI_CLASS] != ELFCLASS64) {
        fprintf(stderr, "not a 64-bit ELF file\n");
        return 1;
    }

    Elf64_Phdr *ph = (Elf64_Phdr *)(map + eh->e_phoff);
    Elf64_Phdr *dyn = NULL;
    for (int i = 0; i < eh->e_phnum; i++) {
        if (ph[i].p_type == PT_DYNAMIC)
            dyn = &ph[i];
    }
    if (!dyn) {
        fprintf(stderr, "no PT_DYNAMIC segment\n");
        return 1;
    }

    Elf64_Dyn *d = (Elf64_Dyn *)(map + dyn->p_offset);
    int changed = 0;
    for (unsigned i = 0; i < dyn->p_filesz / sizeof(Elf64_Dyn); i++) {
        if (d[i].d_tag == DT_FLAGS_1) {
            if (d[i].d_un.d_val & DF_1_PIE) {
                d[i].d_un.d_val &= ~(uint64_t)DF_1_PIE;
                changed = 1;
            }
            break;
        }
        if (d[i].d_tag == DT_NULL)
            break;
    }

    munmap(map, size);
    close(fd);

    if (changed) {
        printf("%s: DF_1_PIE cleared\n", argv[1]);
        return 0;
    }
    printf("%s: DF_1_PIE was not set\n", argv[1]);
    return 0;
}
