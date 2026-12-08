#include "funcs5.h"

int main() {
    // стандартные флаги
    overfprintf(stdout, "standart: %d, %f, %s, %p\n", 42, 3.14, "Hello", (void*)main);
    
    overfprintf(stdout, "1000%%, 100%%\n");
    overfprintf(stdout, "проценты: %%%%\n");

    // %Ro
    overfprintf(stdout, "Ro: %Ro\n", 42);
    overfprintf(stdout, "Ro: %Ro\n", 1994);
    
    // %Zr
    overfprintf(stdout, "Zr: %Zr\n", 10);
    overfprintf(stdout, "Zr: %Zr\n", 0);
    
    // %Cv, %CV
    overfprintf(stdout, "Cv: %Cv\n", 255, 16);
    overfprintf(stdout, "CV: %CV\n", 255, 16);
    overfprintf(stdout, "Cv: %Cv\n", 42, 2);
    
    // %to, %TO
    overfprintf(stdout, "to: %to\n", "1a", 16);
    overfprintf(stdout, "TO: %TO\n", "1A", 16);
    
    // m..
    int num = 42;
    overfprintf(stdout, "mi: %mi\n", num);
    unsigned int unum = 42;
    overfprintf(stdout, "mu: %mu\n", unum);
    overfprintf(stdout, "mf: %mf\n", 3.14f);
    overfprintf(stdout, "md: %md\n", 3.14);

    printf("oversprintf:\n");

    char *buffer = (char *)malloc(CAPACITY * sizeof(char));
    if (buffer == NULL) {
        printf("Не удалось выделить память.\n");
        return 1;
    }
    
    status st = oversprintf(buffer, "standart: %d, Ro: %Ro, Zr: %Zr", 2023, 2023, 2023);
    
    if (st == SUCCESS) printf("%s\n", buffer);
    else print_error(st);

    free(buffer);
    return 0;
}
