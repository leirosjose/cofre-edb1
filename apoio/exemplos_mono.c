/* exemplos_mono.c: três programas para cifrar e decifrar com o
   Monocypher 4.0.2 (material de apoio). Cada um é escolhido por uma
   macro e usa hex.c, aleatorio.c e, nos dois últimos, cripto.c.
   Dentro de apoio/, no Linux:
     M="-I../monocypher ../monocypher/monocypher.c"
     gcc -Wall -Wextra -std=c11 -DEX1 exemplos_mono.c hex.c \
         aleatorio.c $M -o ex1
     gcc -Wall -Wextra -std=c11 -DEX2 exemplos_mono.c hex.c \
         aleatorio.c cripto.c $M -o ex2      (o mesmo com -DEX3) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "monocypher.h"

void para_hex(const uint8_t *b, size_t n, char *saida);   /* hex.c */
int de_hex(const char *s, uint8_t *b, size_t n);          /* hex.c */
int bytes_aleatorios(uint8_t *buf, size_t n);         /* aleatorio.c */
int derivar_chave(const char *senha, const uint8_t sal[16],
                  uint8_t chave[32]);                    /* cripto.c */

#ifdef EX1
// #trecho: ex1
/* Exemplo 1: cifrar e decifrar com uma chave de 32 bytes pronta.
   É o mínimo da API: lock cifra, unlock confere e decifra. */
int main(void) {
    const char *texto = "ola, cofre";
    size_t n = strlen(texto);
    uint8_t chave[32], nonce[24], tag[16];
    uint8_t cifrado[64], claro[64];
    char hex[2 * 64 + 1];

    bytes_aleatorios(chave, 32);      /* no cofre, vem da senha */
    bytes_aleatorios(nonce, 24);      /* novo a cada cifragem */

    /* cifrar: n bytes de texto viram n bytes de cifrado + tag */
    crypto_aead_lock(cifrado, tag, chave, nonce,
                     NULL, 0,                    /* sem ad */
                     (const uint8_t *)texto, n);
    para_hex(cifrado, n, hex);
    printf("cifrado: %s\n", hex);
    para_hex(tag, 16, hex);
    printf("tag:     %s\n", hex);

    /* decifrar: 0 se a tag confere, -1 se algo mudou */
    if (crypto_aead_unlock(claro, tag, chave, nonce, NULL, 0,
                           cifrado, n) == 0)
        printf("claro:   %.*s\n", (int)n, (const char *)claro);

    cifrado[0] ^= 1;                  /* troca um bit */
    if (crypto_aead_unlock(claro, tag, chave, nonce, NULL, 0,
                           cifrado, n) != 0)
        printf("um bit trocado: recusado\n");

    crypto_wipe(chave, sizeof chave);
    crypto_wipe(claro, sizeof claro);
    return 0;
}
// #fim
#endif

#ifdef EX2
// #trecho: ex2
/* Exemplo 2: cifrar com senha e imprimir os campos do safe.json.
   Uso: ./ex2 SENHA CHAVE TEXTO  (só no exemplo a senha vai no
   argv; o cofre a lê da entrada padrão). */
int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "uso: %s SENHA CHAVE TEXTO\n", argv[0]);
        return 1;
    }
    const char *senha = argv[1], *chave = argv[2], *texto = argv[3];
    size_t n = strlen(texto);
    uint8_t sal[16], nonce[24], k[32];
    uint8_t *cif = malloc(n + 16);           /* cifrado + tag */
    char *hex = malloc(2 * (n + 24) + 1);    /* cabe nonce e valor */
    int ok = cif != NULL && hex != NULL
             && bytes_aleatorios(sal, 16) == 0
             && bytes_aleatorios(nonce, 24) == 0
             && derivar_chave(senha, sal, k) == 0;
    if (ok) {
        /* a tag vai logo depois do cifrado: cif + n */
        crypto_aead_lock(cif, cif + n, k, nonce,
                         (const uint8_t *)chave, strlen(chave),
                         (const uint8_t *)texto, n);
        crypto_wipe(k, sizeof k);
        para_hex(sal, 16, hex);
        printf("\"sal\": \"%s\",\n", hex);
        para_hex(nonce, 24, hex);
        printf("\"nonce\": \"%s\",\n", hex);
        para_hex(cif, n + 16, hex);
        printf("\"valor\": \"%s\"\n", hex);
    }
    free(cif);
    free(hex);
    return ok ? 0 : 1;
}
// #fim
#endif

#ifdef EX3
// #trecho: ex3
/* Exemplo 3: decifrar uma entrada lida do safe.json.
   Só com a senha, usa a "chave1" do exemplo do enunciado
   (a senha certa é abc). Uso: ./ex3 SENHA [CHAVE SAL NONCE VALOR] */
int main(int argc, char **argv) {
    const char *senha = argc > 1 ? argv[1] : "abc";
    const char *chave = "chave1";
    const char *sal_hex = "901d8d8aa295faa4ffdb1e5ee5a86d5f";
    const char *nonce_hex =
        "32f32549a97a2f3bbd452b099e7a11533d63152df378d687";
    const char *valor_hex =
        "93483263b3d1a102519f9d4a3480c8053fcf997843c6a8";
    if (argc == 6) {
        chave = argv[2];
        sal_hex = argv[3];
        nonce_hex = argv[4];
        valor_hex = argv[5];
    }
    size_t h = strlen(valor_hex);
    if (h % 2 != 0 || h < 32) return 4;      /* precisa da tag */
    size_t n = h / 2 - 16;                   /* bytes do texto */
    uint8_t sal[16], nonce[24], k[32];
    uint8_t *cif = malloc(n + 16);
    char *claro = malloc(n + 1);
    int r = 4;                               /* 4: hex inválido */
    if (cif != NULL && claro != NULL
        && de_hex(sal_hex, sal, 16) == 0
        && de_hex(nonce_hex, nonce, 24) == 0
        && de_hex(valor_hex, cif, n + 16) == 0
        && derivar_chave(senha, sal, k) == 0) {
        r = crypto_aead_unlock((uint8_t *)claro, cif + n, k, nonce,
                               (const uint8_t *)chave, strlen(chave),
                               cif, n) == 0 ? 0 : 3;
        crypto_wipe(k, sizeof k);
    }
    if (r == 0) {
        claro[n] = '\0';                 /* o cifrado não tem '\0' */
        printf("%s\n", claro);
        crypto_wipe(claro, n);
    } else if (r == 3) {
        fprintf(stderr, "senha incorreta ou entrada adulterada\n");
    } else {
        fprintf(stderr, "hexadecimal inválido\n");
    }
    free(cif);
    free(claro);
    return r;
}
// #fim
#endif
