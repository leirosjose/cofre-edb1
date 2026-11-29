/* arquivo.h: ler e gravar o safe.json (etapa 2).
 * Sugestão de interface: o grupo pode mudar este arquivo. */
#ifndef ARQUIVO_H
#define ARQUIVO_H

#include "dict.h"

/* Lê o arquivo e insere cada entrada em d. Arquivo inexistente é o
   cofre vazio (devolve 0). Devolve -1 se o formato estiver errado ou
   a leitura falhar; nesse caso o programa sai com o código 4. */
int arquivo_carregar(const char *nome, Dict *d);

/* Grava todas as entradas de d em "nome.tmp" e renomeia por cima de
   nome. Devolve 0 se deu certo e -1 se não. */
int arquivo_salvar(const char *nome, const Dict *d);

#endif
