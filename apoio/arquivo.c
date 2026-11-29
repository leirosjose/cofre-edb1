/* arquivo.c: ler e gravar um arquivo de texto inteiro (material de apoio).
   Compile o teste com: gcc -Wall -Wextra -std=c11 -DTESTE arquivo.c */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// #trecho: ler
/* Devolve o conteúdo inteiro, terminado em '\0', ou NULL.
   Se o arquivo não existe, *nao_existe vira 1. */
char *ler_arquivo(const char *nome, int *nao_existe) {
    *nao_existe = 0;
    FILE *f = fopen(nome, "rb");
    if (f == NULL) {
        if (errno == ENOENT) *nao_existe = 1;
        return NULL;
    }
    char *buf = NULL;
    long n;
    if (fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) >= 0) {
        rewind(f);
        buf = malloc((size_t)n + 1);
        size_t lidos = buf ? fread(buf, 1, (size_t)n, f) : 0;
        if (buf != NULL && lidos == (size_t)n) {
            buf[n] = '\0';
        } else {
            free(buf);
            buf = NULL;
        }
    }
    fclose(f);
    return buf;
}
// #fim

// #trecho: escape
/* Escreve s entre aspas, escapando aspas e barra invertida. */
void escrever_string(FILE *f, const char *s) {
    fputc('"', f);
    for (; *s != '\0'; s++) {
        if (*s == '"' || *s == '\\') fputc('\\', f);
        fputc(*s, f);
    }
    fputc('"', f);
}
// #fim

// #trecho: gravar
/* Grava em "nome.tmp" e só então troca pelo original. */
int gravar_seguro(const char *nome,
                  void (*escrever)(FILE *, void *), void *ctx) {
    char tmp[256];
    snprintf(tmp, sizeof tmp, "%s.tmp", nome);
    FILE *f = fopen(tmp, "wb");
    if (f == NULL) { perror(tmp); return -1; }
    escrever(f, ctx);               /* fprintf, fputs, fputc... */
    int erro = ferror(f);
    if (fclose(f) != 0 || erro) { remove(tmp); return -1; }
    /* no Linux, rename troca o arquivo de uma vez, por cima */
    if (rename(tmp, nome) != 0) { perror("rename"); return -1; }
    return 0;
}
// #fim

#ifdef TESTE
static void exemplo(FILE *f, void *ctx) {
    (void)ctx;
    fputs("{\n  ", f);
    escrever_string(f, "citacao");
    fputs(": ", f);
    escrever_string(f, "disse \"oi\" \\o/");
    fputs("\n}\n", f);
}
int main(void) {
    int nao_existe;
    char *s = ler_arquivo("nao_existe.json", &nao_existe);
    printf("inexistente: %s, nao_existe=%d\n", s ? "lido" : "NULL", nao_existe);
    if (gravar_seguro("teste.json", exemplo, NULL) != 0) return 1;
    s = ler_arquivo("teste.json", &nao_existe);
    if (s == NULL) return 1;
    fputs(s, stdout);
    free(s);
    return 0;
}
#endif
