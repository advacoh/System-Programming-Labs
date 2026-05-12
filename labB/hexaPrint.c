#include <stdio.h>
#include <stdlib.h>

#define CHUNK 16  

static void PrintHex(const unsigned char *buffer, size_t length) {
    for (size_t i = 0; i < length; i++) {
        printf("%02X", buffer[i]);
        if (i + 1 < length) printf(" ");
    }
    printf("\n");
}


int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s FILE\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "rb");
    if (!file) {
        perror("Error opening file");
        return 1;
    }


    unsigned char buffer[CHUNK];
    size_t bytesRead;

    while ((bytesRead = fread(buffer, 1, CHUNK, file)) > 0) {
        PrintHex(buffer, bytesRead);
    }

    if (ferror(file)) {
        perror("fread");
        fclose(file);
        return 1;
    }

    fclose(file);
    return 0;
}
