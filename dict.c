/* dict.c: tabela hash do grupo (etapa 1)
 * djb2 + encadeamento, dobra qnd a carga passa de 0.75
 */
#include "dict.h"

#include <stdlib.h>
#include <string.h>

#define LIMITE_CARGA 0.75
#define BALDES_MIN   8

typedef struct No {
    char *chave;
    Entrada e;
    struct No *prox;
} No;

struct Dict {
    No **baldes;   // cada balde eh uma lista
    size_t m;      // qtd de baldes
    size_t n;      // qtd de pares
};

// djb2: h = h*33 + letra
static unsigned long hash(const char *chave) {
    unsigned long h = 5381;
    for (int i = 0; chave[i] != '\0'; i++)
        h = h * 33 + (unsigned char)chave[i];
    return h;
}

static size_t indice(const char *chave, size_t m) {
    return hash(chave) % m;
}

// strdup n existe no c11
static char *copiar_texto(const char *s) {
    if (s == NULL) return NULL;
    char *c = malloc(strlen(s) + 1);
    if (c != NULL) strcpy(c, s);
    return c;
}

static void liberar_entrada(Entrada *e) {
    free(e->valor);
    free(e->sal);
    free(e->nonce);
}

static int copiar_entrada(const Entrada *e, Entrada *destino) {
    Entrada c;
    c.safe = e->safe;
    c.valor = copiar_texto(e->valor);
    c.sal = copiar_texto(e->sal);
    c.nonce = copiar_texto(e->nonce);
    if ((e->valor && !c.valor) || (e->sal && !c.sal) || (e->nonce && !c.nonce)) {
        liberar_entrada(&c);
        return -1;
    }
    *destino = c;
    return 0;
}

static void liberar_no(No *no) {
    free(no->chave);
    liberar_entrada(&no->e);
    free(no);
}

static No *achar(const Dict *d, const char *chave) {
    No *no = d->baldes[indice(chave, d->m)];
    while (no != NULL) {
        if (strcmp(no->chave, chave) == 0) return no;
        no = no->prox;
    }
    return NULL;
}

// so muda os nos de lista, n copia nd
static int redimensionar(Dict *d, size_t novo_m) {
    No **novos = calloc(novo_m, sizeof(No *));
    if (novos == NULL) return -1;

    for (size_t i = 0; i < d->m; i++) {
        No *no = d->baldes[i];
        while (no != NULL) {
            No *prox = no->prox;
            size_t j = indice(no->chave, novo_m);
            no->prox = novos[j];
            novos[j] = no;
            no = prox;
        }
    }
    free(d->baldes);
    d->baldes = novos;
    d->m = novo_m;
    return 0;
}

Dict *dict_criar(size_t capacidade) {
    size_t m = BALDES_MIN;
    while (capacidade > LIMITE_CARGA * m)
        m = m * 2;

    Dict *d = malloc(sizeof(Dict));
    if (d == NULL) return NULL;
    d->baldes = calloc(m, sizeof(No *));
    if (d->baldes == NULL) {
        free(d);
        return NULL;
    }
    d->m = m;
    d->n = 0;
    return d;
}

void dict_destruir(Dict *d) {
    if (d == NULL) return;
    for (size_t i = 0; i < d->m; i++) {
        No *no = d->baldes[i];
        while (no != NULL) {
            No *prox = no->prox;
            liberar_no(no);
            no = prox;
        }
    }
    free(d->baldes);
    free(d);
}

int dict_inserir(Dict *d, const char *chave, const Entrada *e) {
    // ja existe, so troca
    No *existe = achar(d, chave);
    if (existe != NULL) {
        Entrada nova;
        if (copiar_entrada(e, &nova) != 0) return -1;
        liberar_entrada(&existe->e);
        existe->e = nova;
        return 0;
    }

    // ia passar do limite, dobra antes
    if (d->n + 1 > LIMITE_CARGA * d->m &&
        redimensionar(d, d->m * 2) != 0) return -1;

    No *no = malloc(sizeof(No));
    if (no == NULL) return -1;
    no->chave = copiar_texto(chave);
    if (no->chave == NULL) {
        free(no);
        return -1;
    }
    if (copiar_entrada(e, &no->e) != 0) {
        free(no->chave);
        free(no);
        return -1;
    }

    // entra na cabeça da lista
    size_t i = indice(chave, d->m);
    no->prox = d->baldes[i];
    d->baldes[i] = no;
    d->n++;
    return 1;
}

const Entrada *dict_buscar(const Dict *d, const char *chave) {
    No *no = achar(d, chave);
    if (no == NULL) return NULL;
    return &no->e;
}

int dict_remover(Dict *d, const char *chave) {
    size_t i = indice(chave, d->m);
    No *anterior = NULL;
    No *no = d->baldes[i];

    while (no != NULL) {
        if (strcmp(no->chave, chave) == 0) {
            // se era o primeiro, o balde aponta pro prox
            if (anterior == NULL)
                d->baldes[i] = no->prox;
            else
                anterior->prox = no->prox;
            liberar_no(no);
            d->n--;
            return 1;
        }
        anterior = no;
        no = no->prox;
    }
    return 0;
}

size_t dict_tamanho(const Dict *d) {
    return d->n;
}

double dict_carga(const Dict *d) {
    return (double)d->n / d->m;
}

void dict_percorrer(const Dict *d,
                    void (*visitar)(const char *chave,
                                    const Entrada *e, void *ctx),
                    void *ctx) {
    for (size_t i = 0; i < d->m; i++) {
        No *no = d->baldes[i];
        while (no != NULL) {
            visitar(no->chave, &no->e, ctx);
            no = no->prox;
        }
    }
}
