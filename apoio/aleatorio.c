/* aleatorio.c: bytes aleatórios do Linux (material de apoio).
   Compile o teste com: gcc -Wall -Wextra -std=c11 -DTESTE aleatorio.c */
// #trecho: aleatorio
#define _DEFAULT_SOURCE        /* expõe getrandom com -std=c11 */
#include <stddef.h>
#include <stdint.h>
#include <sys/random.h>        /* getrandom, glibc 2.25 em diante */
#include <sys/types.h>

/* Enche buf com n bytes imprevisíveis do kernel; 0 ok, -1 erro.
   Nunca use rand(): ele é previsível e não serve para cripto. */
int bytes_aleatorios(uint8_t *buf, size_t n) {
    size_t lidos = 0;
    while (lidos < n) {        /* getrandom pode entregar menos */
        ssize_t r = getrandom(buf + lidos, n - lidos, 0);
        if (r < 0) return -1;
        lidos += (size_t)r;
    }
    return 0;
}
// #fim

#ifdef TESTE
#include <stdio.h>
int main(void) {
    uint8_t a[24], b[24];
    if (bytes_aleatorios(a, 24) != 0 || bytes_aleatorios(b, 24) != 0)
        return 1;
    for (int i = 0; i < 24; i++) printf("%02x", a[i]);
    printf("\n");
    for (int i = 0; i < 24; i++) printf("%02x", b[i]);
    printf("\n");
    return 0;
}
#endif
