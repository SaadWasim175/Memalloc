#include <stdio.h>
#include "memalloc.h"

int main() {
    memory_init();

    char *fruit = memalloc(6, SPEED_EFFICIENT);
    fruit[0] = 'a';
    fruit[1] = 'p';
    fruit[2] = 'p';
    fruit[3] = 'l';
    fruit[4] = 'e';
    fruit[5] = ' ';

    printf("Memalloc'ed string is %s\n", fruit);

    fruit = rememalloc(fruit, 13);

    fruit[6] = 'b';
    fruit[7] = 'a';
    fruit[8] = 'n';
    fruit[9] = 'a';
    fruit[10] = 'n';
    fruit[11] = 'a';
    fruit[12] = '\0';

    printf("Memalloc'ed string is %s\n", fruit);

    free_all();
    return 0;
}