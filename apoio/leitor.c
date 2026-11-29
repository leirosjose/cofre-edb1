/* leitor.c: peças de um leitor de JSON simples (material de apoio).
   Compile o teste com: gcc -Wall -Wextra -std=c11 -DTESTE leitor.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// #trecho: leitor
/* O leitor anda por uma string; p aponta o próximo caractere. */
typedef struct { const char *p; } Leitor;

static void pular_espacos(Leitor *l) {
    while (*l->p == ' ' || *l->p == '\n' || *l->p == '\r'
           || *l->p == '\t')
        l->p++;
}

/* Consome o caractere c (depois de espaços); 1 se achou. */
static int esperar(Leitor *l, char c) {
    pular_espacos(l);
    if (*l->p != c) return 0;
    l->p++;
    return 1;
}
// #fim

// #trecho: ler_string
/* Lê "texto" com \" e \\; devolve uma cópia em malloc ou NULL. */
static char *ler_string(Leitor *l) {
    if (!esperar(l, '"')) return NULL;
    size_t cap = 16, n = 0;
    char *s = malloc(cap);
    while (s != NULL) {
        char c = *l->p;
        if (c == '\0') break;            /* acabou sem fechar */
        l->p++;
        if (c == '"') {                  /* a aspa final */
            s[n] = '\0';
            return s;
        }
        if (c == '\\') {
            c = *l->p;
            if (c != '"' && c != '\\') break;  /* inválido */
            l->p++;
        }
        if (n + 1 == cap) {              /* falta espaço */
            char *maior = realloc(s, cap *= 2);
            if (maior == NULL) break;
            s = maior;
        }
        s[n++] = c;
    }
    free(s);
    return NULL;
}
// #fim

#ifdef TESTE
int main(void) {
    Leitor l = { "  { \"conta do banco\" :\n \"disse \\\"oi\\\" \\\\o/\" }" };
    char *k = NULL, *v = NULL;
    if (esperar(&l, '{') && (k = ler_string(&l)) && esperar(&l, ':')
        && (v = ler_string(&l)) && esperar(&l, '}')) {
        printf("[%s] -> [%s]\n", k, v);
    } else {
        printf("formato invalido\n");
    }
    free(k);
    free(v);
    Leitor ruim = { "\"sem fim" };
    char *x = ler_string(&ruim);
    printf("sem fim: %s\n", x ? x : "NULL");
    Leitor esc = { "\"a\\nb\"" };
    x = ler_string(&esc);
    printf("escape invalido: %s\n", x ? x : "NULL");
    Leitor barra = { "\"abc\\" };
    x = ler_string(&barra);
    printf("barra no fim: %s\n", x ? x : "NULL");
    Leitor longo = { "\"0123456789abcdefghijklmnopqrstuvwxyz\"" };
    x = ler_string(&longo);
    printf("longo: %s\n", x ? x : "NULL");
    free(x);
    return 0;
}
#endif
