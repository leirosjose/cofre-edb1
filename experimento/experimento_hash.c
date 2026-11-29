/* experimento_hash.c: compara 3 hashes nas chaves do grupo, pro RELATORIO.md
 *   gcc -Wall -Wextra -std=c11 experimento/experimento_hash.c -o /tmp/exp && /tmp/exp
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX 2000

uint64_t soma(const char *s) {
    uint64_t h = 0;
    for (; *s; s++) h += (unsigned char)*s;
    return h;
}

uint64_t djb2(const char *s) {
    uint64_t h = 5381;
    for (; *s; s++) h = h * 33 + (unsigned char)*s;
    return h;
}

uint64_t fnv1a(const char *s) {
    uint64_t h = 14695981039346656037ULL;
    for (; *s; s++) {
        h ^= (unsigned char)*s;
        h *= 1099511628211ULL;
    }
    return h;
}

// joga n chaves numa tabela e mede
void medir(const char *nome, uint64_t (*hash)(const char *), char chaves[][32], int n) {
    // msm regra do dict.c: começa com 8 e dobra antes de passar de 0.75
    int m = 8;
    for (int i = 1; i <= n; i++)
        if (i > 0.75 * m) m *= 2;

    static int balde[8192];
    memset(balde, 0, sizeof balde);
    for (int i = 0; i < n; i++)
        balde[hash(chaves[i]) % m]++;

    // lista de tamanho L custa 1+2+...+L comparacoes pra achar todo mundo
    int maior = 0;
    double comparacoes = 0;
    for (int b = 0; b < m; b++) {
        if (balde[b] > maior) maior = balde[b];
        comparacoes += balde[b] * (balde[b] + 1) / 2.0;
    }
    printf("%-8s n=%-5d m=%-5d comparacoes por busca=%.2f  maior balde=%d\n",
           nome, n, m, comparacoes / n, maior);
}

void comparar(const char *titulo, char chaves[][32], int n) {
    printf("\n%s\n", titulo);
    medir("soma", soma, chaves, n);
    medir("djb2", djb2, chaves, n);
    medir("FNV-1a", fnv1a, chaves, n);
}

int main(void) {
    static char chaves[MAX][32];

    // chaves q o grupo guardaria num cofre
    const char *grupo[] = {
        "email", "gmail", "email da ufrn", "sigaa", "suap", "moodle imd",
        "github", "gitlab", "linkedin", "nubank", "inter", "banco do brasil",
        "caixa", "pix", "cartao de credito", "netflix", "spotify", "youtube",
        "prime video", "disney plus", "hbo max", "steam", "epic games",
        "riot games", "discord", "whatsapp web", "instagram", "x", "tiktok",
        "wifi casa", "wifi imd", "wifi lab", "roteador", "notebook",
        "celular pin", "icloud", "google drive", "dropbox", "onedrive",
        "chatgpt", "claude", "aws", "azure", "docker hub", "vps",
        "ssh servidor", "banco postgres", "api key", "conta do banco",
        "uber", "99", "ifood", "mercado livre", "amazon", "shopee",
        "gov.br", "detran", "receita federal", "plano de saude", "academia",
    };
    int n = sizeof grupo / sizeof grupo[0];
    for (int i = 0; i < n; i++) strcpy(chaves[i], grupo[i]);
    comparar("chaves do grupo", chaves, n);

    // as 2000 chaves do teste da etapa 1
    for (int i = 0; i < MAX; i++) sprintf(chaves[i], "servico%04d:usuario", i);
    comparar("servico0000..1999 (teste_dict.c)", chaves, MAX);

    return 0;
}
