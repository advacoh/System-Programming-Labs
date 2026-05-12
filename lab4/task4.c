#include <stdio.h>

int count_digits(const char *s) {
    int c = 0;
    if (!s) return 0;

    for (; *s; s++) {
        if (*s >= '0' && *s <= '9')
            c++;
    }
    return c;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Usage: %s <string>\n", argv[0]);
        return 1;
    }
    printf("%d\n", count_digits(argv[1]));
    return 0;
}
