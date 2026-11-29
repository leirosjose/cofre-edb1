/* cripto.c: derivar a chave da senha, cifrar e decifrar com o Monocypher
   (material de apoio). Usa bytes_aleatorios de aleatorio.c.
   Teste: gcc -Wall -Wextra -std=c11 -DEXEMPLO -I../monocypher cripto.c
            aleatorio.c ../monocypher/monocypher.c -o cripto */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "monocypher.h"

int bytes_aleatorios(uint8_t *buf, size_t n);   /* aleatorio.c */

// #trecho: derivar
/* Senha + sal de 16 bytes -> chave de 32 bytes (Argon2id). */
int derivar_chave(const char *senha, const uint8_t sal[16],
                  uint8_t chave[32]) {
    crypto_argon2_config cfg = {
        .algorithm = CRYPTO_ARGON2_ID,
        .nb_blocks = 19456,      /* 19 MiB, em blocos de 1 KiB */
        .nb_passes = 2,
        .nb_lanes  = 1,
    };
    crypto_argon2_inputs ent = {
        .pass = (const uint8_t *)senha,
        .pass_size = (uint32_t)strlen(senha),
        .salt = sal,
        .salt_size = 16,
    };
    /* 19 MiB: no heap, porque na pilha não cabe */
    void *area = malloc((size_t)cfg.nb_blocks * 1024);
    if (area == NULL) return -1;
    crypto_argon2(chave, 32, area, cfg, ent,
                  crypto_argon2_no_extras);
    free(area);
    return 0;
}
// #fim

// #trecho: cifrar
/* Cifra n bytes de claro; cifrado recebe n bytes e tag, 16.
   O dado associado (ad) não é cifrado, mas entra na tag. */
int cifrar(const char *senha, const char *ad,
           const uint8_t *claro, size_t n,
           uint8_t sal[16], uint8_t nonce[24],
           uint8_t *cifrado, uint8_t tag[16]) {
    uint8_t chave[32];
    if (bytes_aleatorios(sal, 16) != 0
        || bytes_aleatorios(nonce, 24) != 0
        || derivar_chave(senha, sal, chave) != 0)
        return -1;
    crypto_aead_lock(cifrado, tag, chave, nonce,
                     (const uint8_t *)ad, strlen(ad), claro, n);
    crypto_wipe(chave, sizeof chave);
    return 0;
}
// #fim

// #trecho: decifrar
/* 0 se a tag confere; -1 se a senha está errada, se algum byte
   mudou ou se o ad não é o mesmo. Em -1, claro não vale nada. */
int decifrar(const char *senha, const char *ad,
             const uint8_t *cifrado, size_t n,
             const uint8_t sal[16], const uint8_t nonce[24],
             const uint8_t tag[16], uint8_t *claro) {
    uint8_t chave[32];
    if (derivar_chave(senha, sal, chave) != 0) return -1;
    int r = crypto_aead_unlock(claro, tag, chave, nonce,
                               (const uint8_t *)ad, strlen(ad),
                               cifrado, n);
    crypto_wipe(chave, sizeof chave);
    return r;
}
// #fim

#ifdef EXEMPLO
// #trecho: exemplo
int main(void) {
    const char *texto = "segredo";
    size_t n = strlen(texto);
    uint8_t sal[16], nonce[24], tag[16], cif[64], v[64];

    cifrar("abc", "chave1", (const uint8_t *)texto, n,
           sal, nonce, cif, tag);

    /* senha certa e mesmo dado associado: decifra */
    if (decifrar("abc", "chave1", cif, n, sal, nonce, tag, v) == 0)
        printf("certa:  %.*s\n", (int)n, (const char *)v);
    /* senha errada: a tag não confere */
    if (decifrar("abd", "chave1", cif, n, sal, nonce, tag, v) != 0)
        printf("errada: recusada\n");
    /* entrada renomeada no arquivo: o dado associado mudou */
    if (decifrar("abc", "chave9", cif, n, sal, nonce, tag, v) != 0)
        printf("outra chave: recusada\n");
    /* um bit do cifrado trocado */
    cif[0] ^= 1;
    if (decifrar("abc", "chave1", cif, n, sal, nonce, tag, v) != 0)
        printf("adulterado: recusado\n");
    crypto_wipe(v, sizeof v);
    return 0;
}
// #fim
#endif
