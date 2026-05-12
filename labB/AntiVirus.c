#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BUFFER_SIZE 10000
#define RET_OPCODE 0xC3

typedef struct virus {
    unsigned short SigSize;
    char virusName[16];
    unsigned char *sig;  
} virus;

typedef struct link {
    struct link *nextVirus;
    virus *vir;
} link;

static link *SignaturesList = NULL;
virus* readSignature(FILE *fp);
void printSignature(virus *v, FILE *out);
void detect_virus(const unsigned char *buffer, unsigned int size, link *virus_list);
static int g_is_little_endian = 1;


static link* list_append(link* head, virus* data) {
    link *node = (link*)malloc(sizeof(link));
    if (!node) return head;      
    node->vir = data;
    node->nextVirus = NULL;

    if (!head) return node;

    link *p = head;
    while (p->nextVirus) p = p->nextVirus;
    p->nextVirus = node;
    return head;
}

static void list_print(link *virus_list, FILE *out) {
    for (link *p = virus_list; p; p = p->nextVirus) {
        printSignature(p->vir, out);
    }
}

static void list_free(link *virus_list) {
    while (virus_list) {
        link *next = virus_list->nextVirus;
        if (virus_list->vir) {
            free(virus_list->vir->sig);
            free(virus_list->vir);
        }
        free(virus_list);
        virus_list = next;
    }
}

void detect_virus(const unsigned char *buffer, unsigned int size, link *virus_list) {
    if (!buffer || !virus_list) {
        return;
    }

    for (unsigned int i = 0; i < size; i++) {
        for (link *p = virus_list; p != NULL; p = p->nextVirus) {
            virus *v = p->vir;
            if (!v || v->SigSize == 0) {
                continue;
            }

            if (i + v->SigSize <= size) {
                if (memcmp(buffer + i, v->sig, v->SigSize) == 0) {
                    printf("Starting byte location: %u\n", i);
                    printf("Virus name: %s\n", v->virusName);
                    printf("Virus signature size: %u\n\n", (unsigned)v->SigSize);
                }
            }
        }
    }
}
void neutralize_virus(char *fileName, int signatureOffset) {
    FILE *fp = fopen(fileName, "r+b");  // read + write, binary
    if (!fp) {
        perror("fopen");
        return;
    }

    if (fseek(fp, signatureOffset, SEEK_SET) != 0) {
        perror("fseek");
        fclose(fp);
        return;
    }

    unsigned char ret = RET_OPCODE;
    if (fwrite(&ret, 1, 1, fp) != 1) {
        perror("fwrite");
    }

    fclose(fp);
}


static unsigned short read_u16_endian(const unsigned char b[2]) {
    if (g_is_little_endian)
        return (unsigned short)( (unsigned short)b[0] | ((unsigned short)b[1] << 8) );
    else
        return (unsigned short)( ((unsigned short)b[0] << 8) | (unsigned short)b[1] );
}


virus* readSignature(FILE *fp) {
    unsigned char hdr[18];
    size_t n = fread(hdr, 1, sizeof(hdr), fp);
    if (n == 0) {
        return NULL;
    }
    if (n < sizeof(hdr)) {
        return NULL;
    }

    virus *v = (virus*)malloc(sizeof(virus));
    if (!v) return NULL;

    v->SigSize = read_u16_endian(hdr);

    memcpy(v->virusName, hdr + 2, 16);
    v->virusName[15] = '\0';

    if (v->SigSize > 0) {
        v->sig = (unsigned char*)malloc(v->SigSize);
        if (!v->sig) {
            free(v);
            return NULL;
        }
        if (fread(v->sig, 1, v->SigSize, fp) != v->SigSize) {
            free(v->sig);
            free(v);
            return NULL;
        }
    } else {
        v->sig = NULL;
    }

    return v;
}

void printSignature(virus *v, FILE *out) {
    if (!v || !out) return;

    fprintf(out, "Virus name: %s\n", v->virusName);
    fprintf(out, "Virus signature length: %u\n", (unsigned)v->SigSize);
    fprintf(out, "Signature: ");
    for (unsigned i = 0; i < v->SigSize; i++) {
        fprintf(out, "%02X", v->sig[i]);
        if (i + 1 < v->SigSize) fputc(' ', out);
    }
    fputc('\n', out);
    fputc('\n', out); 
}


static void LoadSignatures(void) {
    char path[256];
    unsigned char magic[4];

    printf("Enter signatures file: ");
    if (!fgets(path, sizeof(path), stdin)) {
        puts("Input error");
        return;
    }
    path[strcspn(path, "\n")] = '\0';

    FILE *fp = fopen(path, "rb");
    if (!fp) { perror("fopen"); return; }

    if (fread(magic, 1, 4, fp) != 4) {
        puts("Bad signatures file (short magic)");
        fclose(fp);
        return;
    }

    if (memcmp(magic, "VIRL", 4) == 0) {
        g_is_little_endian = 1;
    } else if (memcmp(magic, "VIRB", 4) == 0) {
        g_is_little_endian = 0;
    } else {
        puts("Bad signatures file (wrong magic)");
        fclose(fp);
        return;
    }

    if (SignaturesList) {
        list_free(SignaturesList);
        SignaturesList = NULL;
    }

 
    for (;;) {
        virus *v = readSignature(fp);
        if (!v) break;              
        SignaturesList = list_append(SignaturesList, v);
    }

    fclose(fp);
    puts("Signatures loaded.");
}
    
static void DetectViruses(void) {
    if (!SignaturesList) {
        puts("No signatures loaded.");
        return;
    }

    char path[256];
    unsigned char buffer[BUFFER_SIZE];

    printf("Enter suspected file: ");
    if (!fgets(path, sizeof(path), stdin)) {
        puts("Input error");
        return;
    }
    path[strcspn(path, "\n")] = '\0';

    FILE *fp = fopen(path, "rb");
    if (!fp) {
        perror("fopen");
        return;
    }

    size_t bytesRead = fread(buffer, 1, BUFFER_SIZE, fp);
    if (ferror(fp)) {
        perror("fread");
        fclose(fp);
        return;
    }

    fclose(fp);
    detect_virus(buffer, (unsigned int)bytesRead, SignaturesList);
}

static void FixFile(void) {
    if (!SignaturesList) {
        puts("No signatures loaded.");
        return;
    }

    char path[256];
    unsigned char buffer[BUFFER_SIZE];

    printf("Enter suspected file: ");
    if (!fgets(path, sizeof(path), stdin)) {
        puts("Input error");
        return;
    }
    path[strcspn(path, "\n")] = '\0';

    FILE *fp = fopen(path, "rb");
    if (!fp) {
        perror("fopen");
        return;
    }

    size_t bytesRead = fread(buffer, 1, BUFFER_SIZE, fp);
    if (ferror(fp)) {
        perror("fread");
        fclose(fp);
        return;
    }

    for (unsigned int i = 0; i < (unsigned int)bytesRead; i++) {
        for (link *p = SignaturesList; p != NULL; p = p->nextVirus) {
            virus *v = p->vir;
            if (!v || v->SigSize == 0)
                continue;

            if (i + v->SigSize <= bytesRead) {
                if (memcmp(buffer + i, v->sig, v->SigSize) == 0) {
                    printf("Neutralizing virus at offset %u:\n", i);
                    printf("  Virus name: %s\n", v->virusName);
                    printf("  Size: %u\n\n", (unsigned)v->SigSize);
                    neutralize_virus(path, (int)i);
                }
            }
        }
    }
}

static void AIAnalyze(void)        { puts("Not implemented yet"); }

static void PrintSignatures(void) { 
    if (!SignaturesList) {
        puts("No signatures loaded.");
        return;
    }
    list_print(SignaturesList, stdout);
}


static void print_menu(void) {
    puts("1) Load signatures");
    puts("2) Print signatures");
    puts("3) Detect viruses");
    puts("4) Fix file");
    puts("5) AI analysis of file");
    puts("6) Quit");
    printf("Select one of the above options: ");
}

int main(void) {
    char line[64];
    int choice;


    for (;;) {
        print_menu();

        if (!fgets(line, sizeof(line), stdin)) {
            puts("");
            break;
        }
        if (sscanf(line, "%d", &choice) != 1) {
            puts("Invalid input");
            continue;
        }

        switch (choice) {
            case 1: LoadSignatures();  break;
            case 2: PrintSignatures(); break;
            case 3: DetectViruses();   break;
            case 4: FixFile();         break;
            case 5: AIAnalyze();       break;
            case 6:
            if (SignaturesList) {
                list_free(SignaturesList);
                SignaturesList = NULL;
            } puts("Bye!");
            return 0;
            default: puts("Invalid option");
        }
    }
    return 0;
}
