#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char* map(char *array, int array_length, char (*f) (char)){
  char* mapped_array = (char*)(malloc(array_length*sizeof(char)));

  if (mapped_array == NULL){
    fprintf(stderr, "memory allocation failed/n");
    exit(1);
  }
  for (int i =0; i< array_length; i++){
    mapped_array[i] = f(array[i]);
  }

  return mapped_array;
}


char my_get(char c) {
    return fgetc(stdin);
}

char cxprt(char c) {
    if (c >= 0x20 && c <= 0x7E)
        printf("%c ", c);
    else
        printf(". ");

    printf("%02X\n", c & 0xFF); 
    return c;
}

char encrypt(char c) {
    if (c >= 0x20 && c <= 0x7E)
        return c + 1;
    else
        return c;
}
 
char decrypt(char c) {
    if (c >= 0x21 && c <= 0x7F)
        return c - 1;
    else
        return c;
}

char dprt(char c) {
    printf("%d\n", c);
    return c;
}

struct fun_desc {
    char *name;
    char (*fun)(char);
};

int main(int argc, char **argv) {
    int base_len = 5;
    char input[128];

    char *carray = calloc(base_len, sizeof(char));
    if (carray == NULL) {
        fprintf(stderr, "memory allocation failed/n");
        exit(1);
    }
    
    struct fun_desc menu[] = {
        {"Get string", my_get},
        {"Print dec", dprt},
        {"Print char/hex", cxprt},
        {"Encrypt", encrypt},
        {"Decrypt", decrypt},
        {NULL, NULL}
    };
    int menu_len = 0;
    while (menu[menu_len].name != NULL) {
        menu_len++;
    }
    
    while(1) {
        printf("Select operation fron the menu:\n");
        for (int i = 0; i < menu_len; i++) {
            printf("%d) %s\n", i, menu[i].name);
        }
        printf("Option: ");

        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("exiting.\n");
            break;
        }
        int choice = atoi(input);

        if (choice < 0 || choice >= menu_len) {
            printf("Not within bounds\n");
            break;  
        }

        printf("Within bounds\n");

        char *new_carray = map(carray, base_len, menu[choice].fun);

        free(carray);  
        carray = new_carray;

        printf("Done.\n\n");

    }
    free(carray);
    return 0;
}
