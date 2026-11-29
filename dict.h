/* dict.h: o TAD dicionário do cofre. CONTRATO: não altere este arquivo.
 *
 * Um dicionário guarda pares (chave, Entrada). A chave é um texto e é
 * única: inserir uma chave que já existe troca a Entrada. O grupo
 * implementa tudo em dict.c, com uma tabela hash própria (função hash,
 * tratamento de colisões e redimensionamento escolhidos e justificados
 * no RELATORIO.md). A struct Dict é definida só em dict.c.
 *
 * Quem chama nunca guarda ponteiros para dentro do dicionário depois de
 * inserir ou remover: a tabela pode crescer, encolher ou se reorganizar.
 */
#ifndef DICT_H
#define DICT_H

#include <stddef.h>

/* O que o cofre guarda para cada chave (os campos do safe.json). */
typedef struct {
    int   safe;    /* 1 se a entrada é cifrada, 0 se está em claro    */
    char *valor;   /* texto em claro, ou hex do cifrado + tag (safe)  */
    char *sal;     /* hex de 16 bytes se safe; NULL se não            */
    char *nonce;   /* hex de 24 bytes se safe; NULL se não            */
} Entrada;

typedef struct Dict Dict;   /* opaco: os campos ficam em dict.c */

/* Cria um dicionário vazio com espaço inicial para "capacidade" pares
   (uma dica; pode ser 0). Devolve NULL se faltar memória. */
Dict *dict_criar(size_t capacidade);

/* Libera tudo, inclusive as cópias de chaves e campos. Aceita NULL. */
void dict_destruir(Dict *d);

/* Associa uma cópia de e à chave. O dicionário copia a chave e cada
   texto não nulo de e (valor, sal, nonce); quem chama continua dono
   dos seus. Devolve 1 se a chave é nova, 0 se trocou uma Entrada
   existente (liberando a antiga) e -1 se faltar memória. */
int dict_inserir(Dict *d, const char *chave, const Entrada *e);

/* A Entrada da chave, ou NULL se ela não existe. O ponteiro só vale
   até a próxima inserção ou remoção, e não deve ser liberado. */
const Entrada *dict_buscar(const Dict *d, const char *chave);

/* Remove a chave e libera as cópias. 1 se removeu, 0 se não existia. */
int dict_remover(Dict *d, const char *chave);

/* Quantos pares há no dicionário. */
size_t dict_tamanho(const Dict *d);

/* Fator de carga: pares guardados divididos pelo número de baldes. */
double dict_carga(const Dict *d);

/* Chama visitar(chave, entrada, ctx) uma vez para cada par, em qualquer
   ordem. visitar não pode inserir nem remover no mesmo dicionário. */
void dict_percorrer(const Dict *d,
                    void (*visitar)(const char *chave,
                                    const Entrada *e, void *ctx),
                    void *ctx);

#endif
