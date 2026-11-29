/* segredo.h: senha e cifra das entradas seguras (etapa 3).
 * Sugestão de interface: o grupo pode mudar este arquivo. */
#ifndef SEGREDO_H
#define SEGREDO_H

#include <stddef.h>
#include "dict.h"

#define SEGREDO_MAX_SENHA 256

/* Escreve "senha: " em stderr e lê uma linha de stdin, sem eco quando
   stdin é o terminal. 0 se leu, -1 se não havia o que ler. */
int segredo_ler_senha(char *senha, size_t tam);

/* Cifra claro com uma chave derivada da senha (Argon2id, sal novo) e
   XChaCha20-Poly1305 (nonce novo), com a chave do cofre como dado
   associado. Preenche e com safe = 1 e sal, nonce e valor em hex,
   alocados com malloc (quem chama libera). 0 ok, -1 erro. */
int segredo_cifrar(const char *senha, const char *chave,
                   const char *claro, Entrada *e);

/* Decifra a entrada segura e. Devolve o texto em claro (malloc,
   terminado em '\0') ou NULL se a senha está errada, se algum campo
   foi mexido ou se o hex é inválido. */
char *segredo_decifrar(const char *senha, const char *chave,
                       const Entrada *e);

#endif
