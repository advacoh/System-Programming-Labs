#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define MEM_BUF_SIZE 10000

/* -------- Global state -------- */
char debug_mode = 0;
char file_name[128] = "";
int unit_size = 1;
unsigned char mem_buf[MEM_BUF_SIZE];
size_t mem_count = 0;
char display_mode = 0; // 0 - hex, 1 - decimal
static char* hex_formats[] = {"%#hhx\n", "%#hx\n", "No such unit\n", "%#x\n"};
static char* dec_formats[] = {"%#hhd\n", "%#hd\n", "No such unit\n", "%#d\n"};


/* -------- Menu item struct -------- */
typedef struct menu_item {
    const char *name;
    void (*fun)();
} menu_item_t;

/* -------- Helpers -------- */
static void print_debug_state_if_needed(void) {
    if (!debug_mode) return;

    fprintf(stderr, "Debug:\n");
    fprintf(stderr, "unit_size = %d\n", unit_size);
    fprintf(stderr, "file_name = '%s'\n", file_name);
    fprintf(stderr, "mem_count = %zu\n", mem_count);
}

/* -------- Menu functions -------- */
static void toggle_debug_mode(void) {
    debug_mode = !debug_mode;
    if (debug_mode)
        fprintf(stderr, "Debug flag now on\n");
    else
        fprintf(stderr, "Debug flag now off\n");
}

static void set_file_name(void) {
    char line[256];

    printf("Please enter file name\n");
    if (!fgets(line, sizeof(line), stdin)) {
        fprintf(stderr, "Error: failed to read file name\n");
        return;
    }

    // remove trailing newline
    line[strcspn(line, "\n")] = '\0';

    // copy safely
    strncpy(file_name, line, sizeof(file_name) - 1);
    file_name[sizeof(file_name) - 1] = '\0';

    if (debug_mode) {
        fprintf(stderr, "Debug: file name set to '%s'\n", file_name);
    }
}

static void set_unit_size(void) {
    char line[256];
    int new_size = 0;

    printf("Please enter unit size (1, 2, or 4)\n");
    if (!fgets(line, sizeof(line), stdin)) {
        fprintf(stderr, "Error: failed to read unit size\n");
        return;
    }

    if (sscanf(line, "%d", &new_size) != 1) {
        fprintf(stderr, "Error: invalid input\n");
        return;
    }

    if (new_size == 1 || new_size == 2 || new_size == 4) {
        unit_size = new_size;
        if (debug_mode) {
            fprintf(stderr, "Debug: set size to %d\n", unit_size);
        }
    } else {
        fprintf(stderr, "Error: invalid unit size (must be 1, 2, or 4)\n");
    }
}

void load_into_memory(void) {
    FILE *fd;
    char line[128];
    unsigned int location;
    int length;

    /* 1. Check if file name is set */
    if (file_name[0] == '\0') {
        printf("Error: file name is not set\n");
        return;
    }

    /* 2. Open file for reading (binary) */
    fd = fopen(file_name, "rb");
    if (!fd) {
        perror("Error opening file");
        return;
    }

    /* 3. Get location and length from user */
    printf("Please enter <location> <length>\n");
    if (!fgets(line, sizeof(line), stdin)) {
        printf("Error reading input\n");
        fclose(fd);
        return;
    }

    if (sscanf(line, "%x %d", &location, &length) != 2) {
        printf("Error: invalid input\n");
        fclose(fd);
        return;
    }

    /* 4. Debug prints */
    if (debug_mode) {
        fprintf(stderr, "Debug: file name = %s\n", file_name);
        fprintf(stderr, "Debug: location = 0x%x\n", location);
        fprintf(stderr, "Debug: length = %d\n", length);
    }

    /* 5. Move file pointer to location */
    if (fseek(fd, location, SEEK_SET) != 0) {
        perror("Error seeking in file");
        fclose(fd);
        return;
    }

    /* 6. Read data into memory buffer */
    mem_count = fread(mem_buf, unit_size, length, fd);

    /* 7. Close file */
    fclose(fd);

    /* 8. Print result */
    printf("Loaded %zu units into memory\n", mem_count);
}

void toggle_display_mode(void) {
    display_mode = !display_mode;

    if (display_mode) {
        printf("Decimal display flag now on, decimal representation\n");
    } else {
        printf("Decimal display flag now off, hexadecimal representation\n");
    }

    if (debug_mode) {
        fprintf(stderr, "Debug: display_mode = %d\n", display_mode);
    }
}

void memory_display(void) {
    char line[128];
    unsigned int addr_input;
    int length;

    unsigned char *addr_ptr = NULL;

    printf("Enter address and length\n");
    if (!fgets(line, sizeof(line), stdin)) {
        printf("Error reading input\n");
        return;
    }

    /* addr in hex, u in decimal */
    if (sscanf(line, "%x %d", &addr_input, &length) != 2) {
        printf("Error: invalid input\n");
        return;
    }

    if (length < 0) {
        printf("Error: length must be non-negative\n");
        return;
    }

    if (debug_mode) {
        fprintf(stderr, "Debug: address = 0x%x\n", addr_input);
        fprintf(stderr, "Debug: length = %d\n", length);
        fprintf(stderr, "Debug: unit_size = %d\n", unit_size);
        fprintf(stderr, "Debug: display_mode = %d\n", display_mode);
    }

    /* addr_input == 0 means start of mem_buf */
    if (addr_input == 0) {
        addr_ptr = mem_buf;
    } else {
        addr_ptr = (unsigned char *)(uintptr_t)addr_input;
    }

    if (display_mode) {
        printf("Decimal\n");
        printf("=======\n");
    } else {
        printf("Hexadecimal\n");
        printf("===========\n");
    }

    for (int i = 0; i < length; i++) {
        unsigned int val = 0;

        /* Copy unit_size bytes into val safely */
        if (unit_size == 1) {
            val = *(unsigned char *)(addr_ptr + i * unit_size);
        } else if (unit_size == 2) {
            val = *(unsigned short *)(addr_ptr + i * unit_size);
        } else if (unit_size == 4) {
            val = *(unsigned int *)(addr_ptr + i * unit_size);
        } else {
            printf("Error: invalid unit size\n");
            return;
        }

        if (display_mode) {
            printf(dec_formats[unit_size - 1], val);
        } else {
            printf(hex_formats[unit_size - 1], val);
        }
    }
}


void save_into_file(void) {
    FILE *fd;
    char line[128];

    unsigned int source_addr_hex;
    unsigned int target_loc_hex;
    int length_units;

    unsigned char *src_ptr;
    long file_size;

    /* 1) Check file name */
    if (file_name[0] == '\0') {
        printf("Error: file name is not set\n");
        return;
    }

    /* 2) Open file for update (read+write), binary, without truncation */
    fd = fopen(file_name, "rb+");
    if (!fd) {
        perror("Error opening file for writing");
        return;
    }

    /* 3) Read user input */
    printf("Please enter <source-address> <target-location> <length>\n");
    if (!fgets(line, sizeof(line), stdin)) {
        printf("Error reading input\n");
        fclose(fd);
        return;
    }

    /* source & target are HEX, length is DEC */
    if (sscanf(line, "%x %x %d", &source_addr_hex, &target_loc_hex, &length_units) != 3) {
        printf("Error: invalid input\n");
        fclose(fd);
        return;
    }

    if (length_units < 0) {
        printf("Error: length must be non-negative\n");
        fclose(fd);
        return;
    }

    /* 4) Debug prints */
    if (debug_mode) {
        fprintf(stderr, "Debug: file name = %s\n", file_name);
        fprintf(stderr, "Debug: source-address = 0x%x\n", source_addr_hex);
        fprintf(stderr, "Debug: target-location = 0x%x\n", target_loc_hex);
        fprintf(stderr, "Debug: length = %d\n", length_units);
        fprintf(stderr, "Debug: unit_size = %d\n", unit_size);
    }

    /* 5) Determine file size */
    if (fseek(fd, 0, SEEK_END) != 0) {
        perror("Error seeking to end of file");
        fclose(fd);
        return;
    }
    file_size = ftell(fd);
    if (file_size < 0) {
        perror("Error getting file size");
        fclose(fd);
        return;
    }

    /* 6) Validate target location */
    long bytes_to_write = (long)length_units * (long)unit_size;

    if ((long)target_loc_hex > file_size) {
        printf("Error: target-location is beyond end of file\n");
        fclose(fd);
        return;
    }

    /* Optional stricter check: don't allow writing past EOF */
    if ((long)target_loc_hex + bytes_to_write > file_size) {
        printf("Error: write exceeds file size\n");
        fclose(fd);
        return;
    }

    /* 7) Choose source pointer */
    if (source_addr_hex == 0) {
        src_ptr = mem_buf;
    } else {
        src_ptr = (unsigned char *)(uintptr_t)source_addr_hex;
    }

    /* 8) Seek to target location and write */
    if (fseek(fd, (long)target_loc_hex, SEEK_SET) != 0) {
        perror("Error seeking to target location");
        fclose(fd);
        return;
    }

    size_t written = fwrite(src_ptr, unit_size, (size_t)length_units, fd);
    if (written != (size_t)length_units) {
        perror("Error writing to file");
        fclose(fd);
        return;
    }

    fclose(fd);

    printf("Saved %d units into file\n", length_units);
}
void memory_modify(void) {
    char line[128];
    unsigned int location_units;
    unsigned int val;

    /* location is given in HEX, but it represents a UNIT INDEX (not byte offset) */
    printf("Please enter <location> <val>\n");
    if (!fgets(line, sizeof(line), stdin)) {
        printf("Error reading input\n");
        return;
    }

    if (sscanf(line, "%x %x", &location_units, &val) != 2) {
        printf("Error: invalid input\n");
        return;
    }

    if (mem_count == 0) {
        printf("Error: memory buffer is empty (use Load Into Memory first)\n");
        return;
    }

    /* Convert unit-index to byte offset */
    size_t byte_offset = (size_t)location_units * (size_t)unit_size;
    size_t max_bytes   = mem_count * (size_t)unit_size;

    if (debug_mode) {
        fprintf(stderr, "Debug: location(units) = 0x%x\n", location_units);
        fprintf(stderr, "Debug: byte_offset = 0x%zx\n", byte_offset);
        fprintf(stderr, "Debug: val = 0x%x\n", val);
        fprintf(stderr, "Debug: unit_size = %d\n", unit_size);
        fprintf(stderr, "Debug: mem_count = %zu\n", mem_count);
        fprintf(stderr, "Debug: max_bytes = %zu\n", max_bytes);
    }

    /* Bounds check: we will write unit_size bytes starting at byte_offset */
    if (byte_offset + (size_t)unit_size > max_bytes) {
        printf("Error: location out of range\n");
        return;
    }

    /* Write val into mem_buf at the computed byte offset */
    if (unit_size == 1) {
        *(unsigned char *)(mem_buf + byte_offset) = (unsigned char)val;
    } else if (unit_size == 2) {
        *(unsigned short *)(mem_buf + byte_offset) = (unsigned short)val;
    } else if (unit_size == 4) {
        *(unsigned int *)(mem_buf + byte_offset) = (unsigned int)val;
    } else {
        printf("Error: invalid unit size\n");
        return;
    }

    printf("Modified memory at unit index 0x%x (byte offset 0x%zx)\n",
           location_units, byte_offset);
}

static void quit_program(void) {
    if (debug_mode) {
        fprintf(stderr, "quitting\n");
    }
    exit(0);
}

/* -------- Menu definition -------- */
static menu_item_t menu[] = {
    {"Toggle Debug Mode", toggle_debug_mode},      // 0
    {"Set File Name", set_file_name},              // 1
    {"Set Unit Size", set_unit_size},              // 2
    {"Load Into Memory", load_into_memory},     // 3
    {"Toggle Display Mode", toggle_display_mode},  // 4
    {"Memory Display", memory_display},       // 5
    {"Save Into File", save_into_file},       // 6
    {"Memory Modify", memory_modify},        // 7
    {"Quit", quit_program},                        // 8
    {NULL, NULL}
};

/* -------- Main loop -------- */
int main(void) {
    char line[256];

    while (1) {
        print_debug_state_if_needed();

        printf("Choose action:\n");
        for (int i = 0; menu[i].name != NULL; i++) {
            printf("%d-%s\n", i, menu[i].name);
        }

        printf("> ");
        if (!fgets(line, sizeof(line), stdin)) {
            // EOF (Ctrl+D)
            printf("\n");
            break;
        }

        int choice = -1;
        if (sscanf(line, "%d", &choice) != 1) {
            fprintf(stderr, "Error: invalid choice\n");
            continue;
        }

        // validate choice
        int menu_len = 0;
        while (menu[menu_len].name != NULL) menu_len++;

        if (choice < 0 || choice >= menu_len) {
            fprintf(stderr, "Error: choice out of range\n");
            continue;
        }

        // call function
        menu[choice].fun();

        printf("\n");
    }

    return 0;
}
