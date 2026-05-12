#include <stdio.h>
#include <string.h>

int debug_mode = 1;
int encode_mode = 0;  
char key[256] = "0";
int key_index = 0;
unsigned char password[] = "my_password1";
FILE *infile = NULL;
FILE *outfile = NULL;

int encode(int c) {
    if (encode_mode == 0){
        return c;
    }
    int k = key[key_index] - '0';
    key_index = (key_index + 1) % strlen(key);

    if (c >= 'A' && c <= 'Z') {
        if (encode_mode == 1) 
            c = 'A' + (c - 'A' + k) % 26;
        else                  
            c = 'A' + (c - 'A' - k + 26) % 26;
    } 
    else if (c >= '0' && c <= '9') {
        if (encode_mode == 1)
            c = '0' + (c - '0' + k) % 10;
        else
            c = '0' + (c - '0' - k + 10) % 10;
    }

    return c;
}

int main(int argc, char *argv[]){
    for (int i = 1; i < argc; i++){
        if (strcmp(argv[i], "-D") == 0){
            debug_mode = 0;
        }
        else if (strncmp
            (argv[i], "+D", 2) == 0){
            if (strcmp(argv[i] + 2, (char *)password) == 0){
                debug_mode = 1;
            }  
        }
        else if (strncmp(argv[i], "+E", 2) == 0) {
            encode_mode = 1;
            strcpy(key, argv[i] + 2);
        }
        else if (strncmp(argv[i], "-E", 2) == 0) {
            encode_mode = -1;
            strcpy(key, argv[i] + 2);
        }
        else if (strncmp(argv[i], "-i", 2) == 0) {
            infile = fopen(argv[i] + 2, "r");
            if (infile == NULL) {
                fprintf(stderr, "Error: cannot open input file %s\n", argv[i] + 2);
                return 1;
            }
        }
        else if (strncmp(argv[i], "-o", 2) == 0) {
            outfile = fopen(argv[i] + 2, "w");
            if (outfile == NULL) {
                fprintf(stderr, "Error: cannot open output file %s\n", argv[i] + 2);
                return 1;
            }
        }
        if (debug_mode){
            fprintf(stderr, "Arg[%d] = %s\n", i, argv[i]);
        }
    }
    if (infile == NULL) infile = stdin;
    if (outfile == NULL) outfile = stdout;


    int c;
    while ((c = fgetc(infile)) != EOF) {
        c = encode(c);  
        fputc(c, outfile);
    }
    if (infile != stdin) fclose(infile);
    if (outfile != stdout) fclose(outfile);
    return 0;
}
// int key_len = 1; 
//
// void set_key(const char *src) {    
//     int j = 0;
//     while (src[j] != '\0' && j < 255) {
//         key[j] = src[j];
//         j++;
//     }
//     key[j] = '\0';
//     key_len = j;        
//     key_index = 0;      
//     if (key_len == 0) { 
//         key[0] = '0';
//         key[1] = '\0';
//         key_len = 1;
//     }
// }