/* segredo.c: senha, Argon2id e XChaCha20-Poly1305 (etapa 3).
 *
 * Use o Monocypher (monocypher/monocypher.h): crypto_argon2,
 * crypto_aead_lock, crypto_aead_unlock e crypto_wipe. Os parâmetros do
 * Argon2id estão no enunciado. Peças prontas para adaptar em
 * apoio/senha.c, apoio/aleatorio.c, apoio/cripto.c e
 * apoio/exemplos_mono.c. Teste com:  make etapa3
 */
#define _DEFAULT_SOURCE        /* getrandom, termios e isatty */
#include "segredo.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "monocypher.h"

int segredo_ler_senha(char *senha, size_t tam) {
    (void)senha; (void)tam;
    return -1;                                 /* TODO */
}

int segredo_cifrar(const char *senha, const char *chave,
                   const char *claro, Entrada *e) {
    (void)senha; (void)chave; (void)claro; (void)e;
    return -1;                                 /* TODO */
}

char *segredo_decifrar(const char *senha, const char *chave,
                       const Entrada *e) {
    (void)senha; (void)chave; (void)e;
    return NULL;                               /* TODO */
}
