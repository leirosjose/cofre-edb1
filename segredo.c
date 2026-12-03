/* Senha e entradas seguras; as primitivas são as do material de apoio. */
#define _DEFAULT_SOURCE
#include "segredo.h"
#include "monocypher.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

void para_hex(const uint8_t *, size_t, char *);
int de_hex(const char *, uint8_t *, size_t);
int cifrar(const char *, const char *, const uint8_t *, size_t,
           uint8_t *, uint8_t *, uint8_t *, uint8_t *);
int decifrar(const char *, const char *, const uint8_t *, size_t,
             const uint8_t *, const uint8_t *, const uint8_t *, uint8_t *);

int segredo_ler_senha(char *senha, size_t tam) {
    if (!senha || tam == 0) return -1;
    int tty = isatty(STDIN_FILENO);
    struct termios antes;
    if (tty) {
        if (tcgetattr(STDIN_FILENO, &antes) != 0) return -1;
        struct termios sem_eco = antes;
        sem_eco.c_lflag &= ~(tcflag_t)(ECHO | ECHONL);
        if (tcsetattr(STDIN_FILENO, TCSANOW, &sem_eco) != 0) return -1;
    }
    fputs("senha: ", stderr);
    fflush(stderr);
    size_t n = 0;
    int c, erro = 0;
    while ((c = getchar()) != EOF && c != '\n') {
        if (c == 0 || n == tam - 1) erro = 1;
        else senha[n++] = (char)c;
    }
    senha[n] = '\0';
    if (tty) {
        if (tcsetattr(STDIN_FILENO, TCSANOW, &antes) != 0) erro = 1;
        fputc('\n', stderr);
    }
    if (erro || ferror(stdin) || (c == EOF && n == 0)) {
        crypto_wipe(senha, tam);
        return -1;
    }
    return 0;
}

int segredo_cifrar(const char *senha, const char *chave,
                   const char *claro, Entrada *e) {
    size_t n = strlen(claro);
    if (n > (SIZE_MAX - 1) / 2 - 16) return -1;
    /* No arquivo, a tag ocupa os últimos 16 bytes do campo valor. */
    uint8_t sal[16], nonce[24];
    uint8_t *dados = malloc(n + 16);
    Entrada nova = {1, malloc(2 * (n + 16) + 1), malloc(33), malloc(49)};
    if (!dados || !nova.valor || !nova.sal || !nova.nonce ||
        cifrar(senha, chave, (const uint8_t *)claro, n,
               sal, nonce, dados, dados + n) != 0) {
        free(dados);
        free(nova.valor);
        free(nova.sal);
        free(nova.nonce);
        return -1;
    }
    para_hex(dados, n + 16, nova.valor);
    para_hex(sal, sizeof sal, nova.sal);
    para_hex(nonce, sizeof nonce, nova.nonce);
    free(dados);
    *e = nova;
    return 0;
}

char *segredo_decifrar(const char *senha, const char *chave, const Entrada *e) {
    if (!e->safe || !e->valor || !e->sal || !e->nonce) return NULL;
    size_t digitos = strlen(e->valor);
    uint8_t sal[16], nonce[24];
    if (digitos < 32 || digitos % 2 || strlen(e->sal) != 32 ||
        strlen(e->nonce) != 48 || de_hex(e->sal, sal, sizeof sal) != 0 ||
        de_hex(e->nonce, nonce, sizeof nonce) != 0) return NULL;
    size_t bytes = digitos / 2, n = bytes - 16;
    uint8_t *dados = malloc(bytes);
    char *claro = malloc(n + 1);
    if (!dados || !claro || de_hex(e->valor, dados, bytes) != 0 ||
        decifrar(senha, chave, dados, n, sal, nonce, dados + n,
                 (uint8_t *)claro) != 0 || memchr(claro, 0, n)) {
        if (claro) crypto_wipe(claro, n + 1);
        free(claro);
        claro = NULL;
    } else {
        claro[n] = '\0';
    }
    free(dados);
    return claro;
}
