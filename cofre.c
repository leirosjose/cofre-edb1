/* cofre.c: o programa (etapas 2 e 3).
 *
 *   ./cofre --get CHAVE
 *   ./cofre --add [--safe] CHAVE VALOR
 *   ./cofre --set CHAVE VALOR
 *   ./cofre --remove CHAVE
 *
 * Na saída padrão, só a resposta: o valor no --get, a chave nos outros.
 * O "senha: " e as mensagens de erro vão para a saída de erro.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "dict.h"
#include "segredo.h"
#include "monocypher.h"

#define ARQUIVO "safe.json"

enum {
    OK           = 0,   /* deu certo                                  */
    ERRO_USO     = 1,   /* operação desconhecida, argumentos errados  */
    ERRO_CHAVE   = 2,   /* --add de chave que existe; demais, ausente */
    ERRO_SENHA   = 3,   /* senha incorreta ou entrada adulterada      */
    ERRO_ARQUIVO = 4    /* safe.json fora do formato                  */
};

typedef enum { GET, ADD, SET, REMOVE } Operacao;

static int texto_valido(const char *s) {
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c < 32 || c > 126) return 0;
    }
    return 1;
}

int main(int argc, char **argv) {
    Operacao op;
    int adicionar_seguro = 0, pos = 2;
    if (argc < 2) goto uso;
    if (strcmp(argv[1], "--get") == 0) op = GET;
    else if (strcmp(argv[1], "--add") == 0) op = ADD;
    else if (strcmp(argv[1], "--set") == 0) op = SET;
    else if (strcmp(argv[1], "--remove") == 0) op = REMOVE;
    else goto uso;
    if (op == ADD && argc > 2 && strcmp(argv[2], "--safe") == 0) {
        adicionar_seguro = 1;
        pos++;
    }
    if (argc != pos + ((op == ADD || op == SET) ? 2 : 1)) goto uso;
    const char *chave = argv[pos];
    const char *valor = (op == ADD || op == SET) ? argv[pos + 1] : NULL;
    if (!texto_valido(chave) || (valor && !texto_valido(valor))) goto uso;

    Dict *d = dict_criar(0);
    int retorno = ERRO_ARQUIVO;
    char senha[SEGREDO_MAX_SENHA] = {0};
    char *claro = NULL;
    Entrada nova = {0, NULL, NULL, NULL};
    if (!d || arquivo_carregar(ARQUIVO, d) != 0) goto fim;

    const Entrada *antiga = dict_buscar(d, chave);
    if ((op == ADD && antiga) || (op != ADD && !antiga)) {
        retorno = ERRO_CHAVE;
        goto fim;
    }
    int seguro = op == ADD ? adicionar_seguro : antiga->safe;

    /* Integração da etapa 3: o módulo segredo implementará estas funções. */
    if (seguro) {
        retorno = ERRO_SENHA;
        if (segredo_ler_senha(senha, sizeof senha) != 0) goto fim;
        if (op != ADD) {
            claro = segredo_decifrar(senha, chave, antiga);
            if (!claro) goto fim;
        }
    }

    if (op == GET) {
        printf("%s\n", seguro ? claro : antiga->valor);
        retorno = OK;
        goto fim;
    }

    retorno = ERRO_ARQUIVO;
    if (op == REMOVE) {
        if (!dict_remover(d, chave)) goto fim;
    } else if (seguro) {
        if (segredo_cifrar(senha, chave, valor, &nova) != 0) goto fim;
        if (dict_inserir(d, chave, &nova) < 0) goto fim;
    } else {
        Entrada comum = {0, (char *)valor, NULL, NULL};
        if (dict_inserir(d, chave, &comum) < 0) goto fim;
    }
    if (arquivo_salvar(ARQUIVO, d) != 0) goto fim;
    printf("%s\n", chave);
    retorno = OK;

fim:
    crypto_wipe(senha, sizeof senha);
    if (claro) {
        crypto_wipe(claro, strlen(claro) + 1);
        free(claro);
    }
    free(nova.valor);
    free(nova.sal);
    free(nova.nonce);
    dict_destruir(d);
    if (retorno != OK) fprintf(stderr, "cofre: operacao falhou (%d)\n", retorno);
    return retorno;

uso:
    fprintf(stderr, "Uso: cofre --get|--remove CHAVE; --add [--safe]|--set CHAVE VALOR\n");
    return ERRO_USO;
}
