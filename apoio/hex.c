/* hex.c: bytes para hexadecimal e de volta (material de apoio).
   Compile o teste com: gcc -Wall -Wextra -std=c11 -DTESTE hex.c */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// #trecho: hex
/* saida precisa de 2n + 1 posições. */
void para_hex(const uint8_t *b, size_t n, char *saida) {
    const char dig[] = "0123456789abcdef";
    for (size_t i = 0; i < n; i++) {
        saida[2 * i]     = dig[b[i] >> 4];
        saida[2 * i + 1] = dig[b[i] & 0x0f];
    }
    saida[2 * n] = '\0';
}

static int valor_hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;                       /* maiúscula também é erro */
}

/* Lê exatamente n bytes de s (2n dígitos); 0 ok, -1 erro. */
int de_hex(const char *s, uint8_t *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int alto = valor_hex(s[2 * i]);
        int baixo = alto < 0 ? -1 : valor_hex(s[2 * i + 1]);
        if (baixo < 0) return -1;
        b[i] = (uint8_t)(alto << 4 | baixo);
    }
    return s[2 * n] == '\0' ? 0 : -1;
}
// #fim

#ifdef TESTE
int main(void) {
    uint8_t b[4] = { 0x00, 0x9f, 0xa0, 0xff }, volta[4];
    char s[9];
    para_hex(b, 4, s);
    printf("%s\n", s);
    printf("de volta: %d, %02x%02x%02x%02x\n", de_hex(s, volta, 4),
           volta[0], volta[1], volta[2], volta[3]);
    printf("curto: %d, longo: %d, maiuscula: %d\n", de_hex("009fa0", volta, 4),
           de_hex("009fa0ff00", volta, 4), de_hex("009FA0FF", volta, 4));
    return 0;
}
#endif
