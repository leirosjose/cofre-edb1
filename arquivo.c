/* arquivo.c: leitor e escritor do safe.json (etapa 2).
 *
 * Formato no enunciado; peças prontas para adaptar em apoio/arquivo.c,
 * apoio/leitor.c e apoio/hex.c. Teste com:  make etapa2
 */
#include "arquivo.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const char *p; } Leitor;

static void espacos(Leitor *l) {
    while (*l->p && strchr(" \t\r\n", *l->p)) l->p++;
}

static int esperar(Leitor *l, char c) {
    espacos(l);
    if (*l->p != c) return 0;
    l->p++;
    return 1;
}

static char *ler_string(Leitor *l) {
    if (!esperar(l, '"')) return NULL;
    size_t cap = 16, n = 0;
    char *s = malloc(cap);
    if (!s) return NULL;
    while (*l->p) {
        unsigned char c = (unsigned char)*l->p++;
        if (c == '"') {
            s[n] = '\0';
            return s;
        }
        if (c == '\\') {
            c = (unsigned char)*l->p;
            if (c != '"' && c != '\\') break;
            l->p++;
        }
        if (c < 32 || c > 126) break;
        if (n + 1 == cap) {
            if (cap > SIZE_MAX / 2) break;
            char *maior = realloc(s, cap * 2);
            if (!maior) break;
            s = maior;
            cap *= 2;
        }
        s[n++] = (char)c;
    }
    free(s);
    return NULL;
}

static int ler_bool(Leitor *l, int *valor) {
    espacos(l);
    if (strncmp(l->p, "true", 4) == 0) {
        *valor = 1;
        l->p += 4;
        return 1;
    }
    if (strncmp(l->p, "false", 5) == 0) {
        *valor = 0;
        l->p += 5;
        return 1;
    }
    return 0;
}

static int hex_valido(const char *s, size_t tamanho) {
    if (!s || strlen(s) != tamanho) return 0;
    for (size_t i = 0; i < tamanho; i++)
        if (!strchr("0123456789abcdef", s[i])) return 0;
    return 1;
}

static void liberar_entrada(Entrada *e) {
    free(e->valor);
    free(e->sal);
    free(e->nonce);
}

/* Os campos podem vir em qualquer ordem, mas cada um só aparece uma vez. */
static int ler_entrada(Leitor *l, Entrada *e) {
    int tem_safe = 0;
    if (!esperar(l, '{')) return 0;
    do {
        char *campo = ler_string(l);
        if (!campo || !esperar(l, ':')) {
            free(campo);
            return 0;
        }
        int ok = 0;
        if (strcmp(campo, "safe") == 0 && !tem_safe) {
            ok = ler_bool(l, &e->safe);
            tem_safe = ok;
        } else if (strcmp(campo, "valor") == 0 && !e->valor) {
            ok = (e->valor = ler_string(l)) != NULL;
        } else if (strcmp(campo, "sal") == 0 && !e->sal) {
            ok = (e->sal = ler_string(l)) != NULL;
        } else if (strcmp(campo, "nonce") == 0 && !e->nonce) {
            ok = (e->nonce = ler_string(l)) != NULL;
        }
        free(campo);
        if (!ok) return 0;
    } while (esperar(l, ','));
    if (!esperar(l, '}') || !tem_safe || !e->valor) return 0;
    if (!e->safe) return !e->sal && !e->nonce;
    size_t n = strlen(e->valor);
    return hex_valido(e->sal, 32) && hex_valido(e->nonce, 48)
        && n >= 32 && n % 2 == 0 && hex_valido(e->valor, n);
}

int arquivo_carregar(const char *nome, Dict *d) {
    FILE *f = fopen(nome, "rb");
    if (!f) return errno == ENOENT ? 0 : -1;
    char *buf = NULL;
    long tamanho;
    if (fseek(f, 0, SEEK_END) == 0 && (tamanho = ftell(f)) >= 0
            && (uintmax_t)tamanho < SIZE_MAX) {
        rewind(f);
        size_t n = (size_t)tamanho;
        buf = malloc(n + 1);
        if (buf && (fread(buf, 1, n, f) != n || memchr(buf, '\0', n))) {
            free(buf);
            buf = NULL;
        }
        if (buf) buf[n] = '\0';
    }
    fclose(f);
    if (!buf) return -1;

    Leitor l = { buf };
    int retorno = -1;
    if (!esperar(&l, '{')) goto fim;
    if (!esperar(&l, '}')) {
        do {
            char *chave = ler_string(&l);
            Entrada e = {0, NULL, NULL, NULL};
            int ok = chave && esperar(&l, ':') && ler_entrada(&l, &e)
                && !dict_buscar(d, chave) && dict_inserir(d, chave, &e) == 1;
            free(chave);
            liberar_entrada(&e);
            if (!ok) goto fim;
        } while (esperar(&l, ','));
        if (!esperar(&l, '}')) goto fim;
    }
    espacos(&l);
    if (*l.p == '\0') retorno = 0;
fim:
    free(buf);
    return retorno;
}

static void escrever_string(FILE *f, const char *s) {
    fputc('"', f);
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') fputc('\\', f);
        fputc(*s, f);
    }
    fputc('"', f);
}

typedef struct { FILE *f; int primeiro; } Escritor;

static void escrever_entrada(const char *chave, const Entrada *e, void *ctx) {
    Escritor *w = ctx;
    FILE *f = w->f;
    if (!w->primeiro) fputs(",\n", f);
    w->primeiro = 0;
    fputs("  ", f);
    escrever_string(f, chave);
    fprintf(f, ": {\"safe\": %s", e->safe ? "true" : "false");
    if (e->safe) {
        fputs(", \"sal\": ", f);
        escrever_string(f, e->sal);
        fputs(", \"nonce\": ", f);
        escrever_string(f, e->nonce);
    }
    fputs(", \"valor\": ", f);
    escrever_string(f, e->valor);
    fputc('}', f);
}

int arquivo_salvar(const char *nome, const Dict *d) {
    size_t n = strlen(nome);
    if (n > SIZE_MAX - 5) return -1;
    char *tmp = malloc(n + 5);
    if (!tmp) return -1;
    snprintf(tmp, n + 5, "%s.tmp", nome);
    FILE *f = fopen(tmp, "wb");
    if (!f) { free(tmp); return -1; }
    Escritor w = { f, 1 };
    fputs("{\n", f);
    dict_percorrer(d, escrever_entrada, &w);
    fputs("\n}\n", f);
    int erro = ferror(f);
    if (fclose(f) != 0) erro = 1;
    if (!erro && rename(tmp, nome) == 0) {
        free(tmp);
        return 0;
    }
    remove(tmp);
    free(tmp);
    return -1;
}
