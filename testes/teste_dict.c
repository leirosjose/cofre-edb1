/* teste_dict.c: testes da etapa 1 (o TAD dicionário). Não edite.
 *
 * Usa só o que está em dict.h. Cada caso imprime "ok" ou "FALHOU" com o
 * motivo, e o programa termina com o código 1 se algum caso falhou.
 * Rode com:  make etapa1      ou, com o sanitizer,  make etapa1 SAN=1
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dict.h"

static int casos = 0, falhas = 0, falhou_agora = 0, linha_falha = 0;
static char motivo[200];

/* confere(condição, mensagem): guarda a primeira falha do caso. */
#define confere(cond, ...)                                        \
    do {                                                          \
        if (!(cond) && !falhou_agora) {                           \
            falhou_agora = 1;                                     \
            linha_falha = __LINE__;                               \
            snprintf(motivo, sizeof motivo, __VA_ARGS__);         \
        }                                                         \
    } while (0)

static void caso(const char *nome, void (*f)(void)) {
    casos++;
    falhou_agora = 0;
    printf("  %-56s ", nome);
    fflush(stdout);
    f();
    if (falhou_agora) {
        falhas++;
        printf("FALHOU\n      %s (teste_dict.c, linha %d)\n",
               motivo, linha_falha);
    } else {
        printf("ok\n");
    }
    fflush(stdout);
}

/* Entrada comum com o valor dado. */
static Entrada comum(const char *valor) {
    Entrada e = { 0, (char *)valor, NULL, NULL };
    return e;
}

/* A chave existe e o valor é o esperado? */
static int tem(const Dict *d, const char *chave, const char *valor) {
    const Entrada *e = dict_buscar(d, chave);
    return e != NULL && e->valor != NULL && strcmp(e->valor, valor) == 0;
}

/* ------------------------------------------------------------------ */

static void t_vazio(void) {
    Dict *d = dict_criar(0);
    confere(d != NULL, "dict_criar(0) devolveu NULL");
    if (d == NULL) return;
    confere(dict_tamanho(d) == 0, "tamanho de um dicionário vazio é %zu",
            dict_tamanho(d));
    confere(dict_buscar(d, "x") == NULL, "buscar num vazio achou algo");
    confere(dict_remover(d, "x") == 0, "remover num vazio devolveu 1");
    dict_destruir(d);
    dict_destruir(NULL);
}

static void t_inserir_trocar(void) {
    Dict *d = dict_criar(8);
    if (d == NULL) { confere(0, "dict_criar devolveu NULL"); return; }
    Entrada a = comum("ana"), b = comum("bia");
    confere(dict_inserir(d, "login", &a) == 1,
            "inserir uma chave nova deve devolver 1");
    confere(tem(d, "login", "ana"), "buscar login não achou ana");
    confere(dict_inserir(d, "login", &b) == 0,
            "inserir chave existente deve devolver 0");
    confere(tem(d, "login", "bia"), "a troca não ficou: esperava bia");
    confere(dict_tamanho(d) == 1, "trocar não pode mudar o tamanho (%zu)",
            dict_tamanho(d));
    confere(dict_remover(d, "login") == 1, "remover devolveu 0");
    confere(dict_buscar(d, "login") == NULL, "a chave removida continua");
    confere(dict_tamanho(d) == 0, "tamanho depois de remover: %zu",
            dict_tamanho(d));
    confere(dict_remover(d, "login") == 0, "remover duas vezes deu 1");
    dict_destruir(d);
}

static void t_copias(void) {
    Dict *d = dict_criar(8);
    if (d == NULL) { confere(0, "dict_criar devolveu NULL"); return; }
    char chave[16] = "banco", valor[16] = "1234";
    char sal[40] = "901d8d8aa295faa4ffdb1e5ee5a86d5f";
    char nonce[56] = "32f32549a97a2f3bbd452b099e7a11533d63152df378d687";
    Entrada e = { 1, valor, sal, nonce };
    dict_inserir(d, chave, &e);
    /* quem chama reaproveita os próprios buffers */
    strcpy(chave, "xxxxx");
    strcpy(valor, "zzzz");
    memset(sal, 'q', 32);
    memset(nonce, 'q', 48);
    const Entrada *g = dict_buscar(d, "banco");
    confere(g != NULL, "a chave não foi copiada: banco sumiu");
    confere(dict_buscar(d, "xxxxx") == NULL,
            "o dicionário guardou o ponteiro da chave, não uma cópia");
    if (g != NULL) {
        confere(g->safe == 1, "safe não foi guardado");
        confere(g->valor && strcmp(g->valor, "1234") == 0,
                "valor não foi copiado");
        confere(g->sal && strcmp(g->sal,
                "901d8d8aa295faa4ffdb1e5ee5a86d5f") == 0,
                "sal não foi copiado");
        confere(g->nonce && strcmp(g->nonce,
                "32f32549a97a2f3bbd452b099e7a11533d63152df378d687") == 0,
                "nonce não foi copiado");
    }
    Entrada c = comum("livre");
    dict_inserir(d, "comum", &c);
    g = dict_buscar(d, "comum");
    confere(g != NULL && g->safe == 0 && g->sal == NULL && g->nonce == NULL,
            "entrada comum deve ter safe 0, sal e nonce NULL");
    dict_destruir(d);
}

static void t_chaves_estranhas(void) {
    Dict *d = dict_criar(8);
    if (d == NULL) { confere(0, "dict_criar devolveu NULL"); return; }
    const char *k[] = { "", " ", "conta do banco", "disse \"oi\" \\o/",
                        "a", "ab", "ba", "Aa", "BB", "AaBB", "BBAa" };
    size_t n = sizeof k / sizeof k[0];
    char v[32];
    for (size_t i = 0; i < n; i++) {
        snprintf(v, sizeof v, "v%zu", i);
        Entrada e = comum(v);
        confere(dict_inserir(d, k[i], &e) == 1,
                "inserir a chave [%s] não deu 1", k[i]);
    }
    for (size_t i = 0; i < n; i++) {
        snprintf(v, sizeof v, "v%zu", i);
        confere(tem(d, k[i], v), "a chave [%s] não tem o valor %s",
                k[i], v);
    }
    confere(dict_tamanho(d) == n, "tamanho %zu, esperado %zu",
            dict_tamanho(d), n);
    dict_destruir(d);
}

#define MUITAS 2000

static void chave_i(char *k, size_t tam, int i) {
    snprintf(k, tam, "servico%04d:usuario", i);
}

static void t_crescer(void) {
    Dict *d = dict_criar(4);
    if (d == NULL) { confere(0, "dict_criar devolveu NULL"); return; }
    char k[32], v[32];
    for (int i = 0; i < MUITAS; i++) {
        chave_i(k, sizeof k, i);
        snprintf(v, sizeof v, "valor %d", i);
        Entrada e = comum(v);
        if (dict_inserir(d, k, &e) != 1) {
            confere(0, "inserir a chave %d não deu 1", i);
            break;
        }
    }
    confere(dict_tamanho(d) == MUITAS, "tamanho %zu, esperado %d",
            dict_tamanho(d), MUITAS);
    double alfa = dict_carga(d);
    /* sem redimensionar, a carga passaria de 400 (2000 em 4 baldes) */
    confere(alfa > 0.0 && alfa <= 1.5,
            "fator de carga %.3f depois de %d chaves: a tabela dobrou?",
            alfa, MUITAS);
    for (int i = 0; i < MUITAS; i++) {
        chave_i(k, sizeof k, i);
        snprintf(v, sizeof v, "valor %d", i);
        if (!tem(d, k, v)) {
            confere(0, "depois de crescer, a chave %d sumiu", i);
            break;
        }
    }
    dict_destruir(d);
}

static void t_remover_e_buscar(void) {
    /* Remove metade das chaves e busca TODAS na mesma execução: com
       endereçamento aberto, uma remoção sem lápide quebra a busca de
       quem foi inserido depois no mesmo agrupamento. */
    Dict *d = dict_criar(4);
    if (d == NULL) { confere(0, "dict_criar devolveu NULL"); return; }
    char k[32], v[32];
    for (int i = 0; i < MUITAS; i++) {
        chave_i(k, sizeof k, i);
        snprintf(v, sizeof v, "valor %d", i);
        Entrada e = comum(v);
        dict_inserir(d, k, &e);
    }
    for (int i = 0; i < MUITAS; i += 2) {
        chave_i(k, sizeof k, i);
        if (dict_remover(d, k) != 1) {
            confere(0, "remover a chave %d não deu 1", i);
            break;
        }
    }
    confere(dict_tamanho(d) == MUITAS / 2, "tamanho %zu, esperado %d",
            dict_tamanho(d), MUITAS / 2);
    for (int i = 0; i < MUITAS; i++) {
        chave_i(k, sizeof k, i);
        snprintf(v, sizeof v, "valor %d", i);
        if (i % 2 == 0 && dict_buscar(d, k) != NULL) {
            confere(0, "a chave %d foi removida mas ainda aparece", i);
            break;
        }
        if (i % 2 == 1 && !tem(d, k, v)) {
            confere(0, "a chave %d sumiu depois de remover vizinhas", i);
            break;
        }
    }
    /* volta tudo: as posições removidas precisam ser reaproveitáveis */
    for (int i = 0; i < MUITAS; i += 2) {
        chave_i(k, sizeof k, i);
        snprintf(v, sizeof v, "de novo %d", i);
        Entrada e = comum(v);
        if (dict_inserir(d, k, &e) != 1) {
            confere(0, "reinserir a chave %d não deu 1", i);
            break;
        }
    }
    confere(dict_tamanho(d) == MUITAS, "tamanho %zu depois de reinserir",
            dict_tamanho(d));
    for (int i = 0; i < MUITAS; i++) {
        chave_i(k, sizeof k, i);
        if (i % 2 == 0) snprintf(v, sizeof v, "de novo %d", i);
        else snprintf(v, sizeof v, "valor %d", i);
        if (!tem(d, k, v)) {
            confere(0, "depois de reinserir, a chave %d está errada", i);
            break;
        }
    }
    dict_destruir(d);
}

static void t_esvaziar(void) {
    /* Inserir e remover muitas vezes não pode travar nem vazar. */
    Dict *d = dict_criar(4);
    if (d == NULL) { confere(0, "dict_criar devolveu NULL"); return; }
    char k[32];
    Entrada e = comum("x");
    for (int rodada = 0; rodada < 5; rodada++) {
        for (int i = 0; i < 500; i++) {
            chave_i(k, sizeof k, i + rodada * 1000);
            dict_inserir(d, k, &e);
        }
        for (int i = 0; i < 500; i++) {
            chave_i(k, sizeof k, i + rodada * 1000);
            dict_remover(d, k);
        }
    }
    confere(dict_tamanho(d) == 0, "sobraram %zu chaves", dict_tamanho(d));
    chave_i(k, sizeof k, 7);
    confere(dict_buscar(d, k) == NULL, "achou uma chave que saiu");
    confere(dict_inserir(d, "ultima", &e) == 1 && tem(d, "ultima", "x"),
            "a tabela não aceita inserir depois de esvaziar");
    dict_destruir(d);
}

typedef struct {
    int visitas[MUITAS];
    int estranhas;
} Contagem;

static void contar(const char *chave, const Entrada *e, void *ctx) {
    Contagem *c = ctx;
    int i;
    if (e == NULL || sscanf(chave, "servico%d:usuario", &i) != 1
        || i < 0 || i >= MUITAS) {
        c->estranhas++;
        return;
    }
    c->visitas[i]++;
}

static void t_percorrer(void) {
    Dict *d = dict_criar(4);
    if (d == NULL) { confere(0, "dict_criar devolveu NULL"); return; }
    char k[32];
    Entrada e = comum("x");
    for (int i = 0; i < MUITAS; i++) {
        chave_i(k, sizeof k, i);
        dict_inserir(d, k, &e);
    }
    for (int i = 0; i < MUITAS; i += 3) {
        chave_i(k, sizeof k, i);
        dict_remover(d, k);
    }
    Contagem *c = calloc(1, sizeof *c);
    if (c == NULL) { dict_destruir(d); return; }
    dict_percorrer(d, contar, c);
    confere(c->estranhas == 0, "percorrer passou %d chaves estranhas",
            c->estranhas);
    for (int i = 0; i < MUITAS; i++) {
        int esperado = i % 3 == 0 ? 0 : 1;
        if (c->visitas[i] != esperado) {
            confere(0, "percorrer visitou a chave %d %d vez(es), e não %d",
                    i, c->visitas[i], esperado);
            break;
        }
    }
    free(c);
    dict_destruir(d);
}

int main(void) {
    printf("etapa 1: o TAD dicionário (dict.c)\n");
    caso("dicionário vazio, destruir(NULL)", t_vazio);
    caso("inserir, buscar, trocar e remover uma chave", t_inserir_trocar);
    caso("a chave e os campos são copiados", t_copias);
    caso("chaves vazias, com espaço, aspas e que colidem", t_chaves_estranhas);
    caso("2000 chaves a partir de dict_criar(4)", t_crescer);
    caso("remover metade e buscar todas", t_remover_e_buscar);
    caso("encher e esvaziar cinco vezes", t_esvaziar);
    caso("percorrer visita cada par uma vez", t_percorrer);
    printf("etapa 1: %d de %d casos ok\n", casos - falhas, casos);
    return falhas == 0 ? 0 : 1;
}
