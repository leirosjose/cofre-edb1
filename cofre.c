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

#define ARQUIVO "safe.json"

enum {
    OK           = 0,   /* deu certo                                  */
    ERRO_USO     = 1,   /* operação desconhecida, argumentos errados  */
    ERRO_CHAVE   = 2,   /* --add de chave que existe; demais, ausente */
    ERRO_SENHA   = 3,   /* senha incorreta ou entrada adulterada      */
    ERRO_ARQUIVO = 4    /* safe.json fora do formato                  */
};

int main(int argc, char **argv) {
    /* TODO, nesta ordem:
       1. Interprete argv. Argumento a mais ou a menos: ERRO_USO.
       2. Crie o Dict e carregue o ARQUIVO (arquivo_carregar).
       3. Confira se a chave existe (ou não, no --add).
       4. Se a entrada é segura (ou é --add --safe), peça a senha
          (segredo_ler_senha) e decifre antes de mexer.
       5. Faça a operação no Dict; grave o arquivo se algo mudou.
       6. Imprima a resposta, apague a senha (crypto_wipe) e libere
          tudo antes de sair. */
    (void)argc;
    (void)argv;
    fprintf(stderr, "cofre: ainda não implementado\n");
    return ERRO_USO;
}
