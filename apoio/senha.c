/* senha.c: ler a senha sem eco no terminal do Linux (material de apoio).
   Compile o teste com: gcc -Wall -Wextra -std=c11 -DTESTE senha.c */
// #trecho: senha
#define _DEFAULT_SOURCE   /* termios e isatty com -std=c11 */
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

/* Mostra "senha: " em stderr e lê uma linha inteira de stdin.
   Sem eco só quando stdin é o terminal; num pipe, lê direto. */
int ler_senha(char *senha, size_t tam) {
    fputs("senha: ", stderr);
    fflush(stderr);
    struct termios antes, sem_eco;
    int tty = isatty(STDIN_FILENO)
              && tcgetattr(STDIN_FILENO, &antes) == 0;
    if (tty) {
        sem_eco = antes;
        sem_eco.c_lflag &= ~(tcflag_t)ECHO;   /* desliga o eco */
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &sem_eco);
    }
    char *ok = fgets(senha, (int)tam, stdin);
    if (tty) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &antes);  /* religa */
        fputc('\n', stderr);    /* o Enter não apareceu na tela */
    }
    if (ok == NULL) return -1;
    senha[strcspn(senha, "\n")] = '\0';
    return 0;
}
// #fim

#ifdef TESTE
int main(void) {
    char s[256];
    if (ler_senha(s, sizeof s) != 0) return 1;
    printf("lida: [%s], %zu caracteres\n", s, strlen(s));
    return 0;
}
#endif
