#include <stdio.h>

int main() {
    int n;
    printf("Digite um numero inteiro: ");
    if (scanf("%d", &n) == 1) {
        printf("Voce digitou: %d\n", n);
        printf("Dobro: %d\n", n * 2);
    } else {
        printf("Ola, Mundo em C!\n");
    }
    return 0;
}
