#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <elf.h>
#include <unistd.h>
extern int startup(int argc, char **argv, void (*start_addr)());

/* Task 1b: Convert ELF flags to mmap protection flags */
int get_mmap_prot(uint32_t p_flags) {
    int prot = 0;
    if (p_flags & PF_R) prot |= PROT_READ;
    if (p_flags & PF_W) prot |= PROT_WRITE;
    if (p_flags & PF_X) prot |= PROT_EXEC;
    return prot;
}

/* Helper function to get the Type string */
const char* get_type_name(uint32_t p_type) {
    switch(p_type) {
        case PT_NULL:    return "NULL";
        case PT_LOAD:    return "LOAD";
        case PT_DYNAMIC: return "DYNAMIC";
        case PT_INTERP:  return "INTERP";
        case PT_NOTE:    return "NOTE";
        case PT_SHLIB:   return "SHLIB";
        case PT_PHDR:    return "PHDR";
        default:         return "UNKNOWN";
    }
}

/* Task 1a: Print information about each Program Header */
void print_phdr(Elf32_Phdr *phdr, int index) {
    printf("%-8s 0x%06x 0x%08x 0x%08x 0x%05x 0x%05x %c%c%c 0x%x\n",
           get_type_name(phdr->p_type),
           phdr->p_offset,
           phdr->p_vaddr,
           phdr->p_paddr,
           phdr->p_filesz,
           phdr->p_memsz,
           (phdr->p_flags & PF_R) ? 'R' : ' ',
           (phdr->p_flags & PF_W) ? 'W' : ' ',
           (phdr->p_flags & PF_X) ? 'E' : ' ',
           phdr->p_align);

}

/* Task 2b: Load a PT_LOAD segment into memory */
void load_phdr(Elf32_Phdr *phdr, int fd) {
    if (phdr->p_type != PT_LOAD) return;

    /* Calculate alignment and padding as per Reading Material */
    uint32_t vaddr = phdr->p_vaddr & 0xfffff000;
    uint32_t offset = phdr->p_offset & 0xfffff000;
    uint32_t padding = phdr->p_vaddr & 0xfff;
    int prot = get_mmap_prot(phdr->p_flags);
    /* Map the segment into memory */
    void *map = mmap((void *)vaddr, 
                     phdr->p_memsz + padding, 
                     prot, 
                     MAP_PRIVATE | MAP_FIXED, 
                     fd, 
                     offset);

    if (map == MAP_FAILED) {
        perror("mmap failed during segment loading");
        exit(1);
    }
    
    print_phdr(phdr, 0);
}

/* Task 0: Iterator function - FIXED to pass 'arg' (the fd) to the function */
int foreach_phdr(void *map_start, void (*func)(Elf32_Phdr *, int), int arg) {
    Elf32_Ehdr *elf_header = (Elf32_Ehdr *)map_start;
    Elf32_Phdr *phdr_table = (Elf32_Phdr *)(map_start + elf_header->e_phoff);

    for (int i = 0; i < elf_header->e_phnum; i++) {
        /* Pass arg (which is our fd) instead of the loop index i */
        func(&phdr_table[i], arg);
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <executable_file>\n", argv[0]);
        return 1;
    }

    /* Open the ELF file - O_RDONLY is enough for MAP_PRIVATE */
    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
        perror("Error opening file");
        return 1;
    }

    struct stat st;
    if (fstat(fd, &st) != 0) {
        perror("Error getting file stats");
        close(fd);
        return 1;
    }

    /* Initial mapping to access headers */
    void *map_start = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (map_start == MAP_FAILED) {
        perror("Error mapping file");
        close(fd);
        return 1;
    }

    printf("Type     Offset   VirtAddr   PhysAddr   FileSiz MemSiz  Flg Align\n");

    /* Execute the iterator with load_phdr */
    foreach_phdr(map_start, (void (*)(Elf32_Phdr *, int))load_phdr, fd);
    Elf32_Ehdr *elf_header = (Elf32_Ehdr *)map_start;
    uint32_t entry_point = elf_header->e_entry;
    /* 2. Define a function pointer 'entry_point' that takes no arguments */
    /* We cast the address to a function type: void function(void) */
    void (*entry_point_func)() = (void (*)())entry_point;
    printf("Loader: Jumping to entry point at 0x%08x\n", entry_point);

    /* Cleanup metadata mapping */
    munmap(map_start, st.st_size);
    startup(argc - 1, argv + 1, entry_point_func);
    close(fd);
    
    return 0;
}