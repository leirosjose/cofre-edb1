# Cofre em C

**Estrutura de Dados Básicas I · IMD/UFRN · 2026.2**

O Cofre guarda pares de chave e valor em `safe.json`. Cada comando carrega as entradas em uma tabela hash, consulta ou altera uma chave e, se houver mudança, salva o arquivo. Cada entrada pode ter sua própria senha.

### Uma consulta no terminal

No Linux, abra a pasta do projeto e execute:

```console
$ make
$ ./cofre --add disciplina "Estrutura de Dados"
disciplina
$ ./cofre --get disciplina
Estrutura de Dados
```

Para guardar um valor cifrado, use `./cofre --add --safe armario "valor de exemplo"`. Ao consultar `./cofre --get armario`, o programa pede a senha dessa entrada.

### Por dentro do projeto

| Componente | Como funciona |
| --- | --- |
| Dicionário | A função djb2 escolhe o balde. Chaves que caem no mesmo balde ficam em uma lista encadeada. |
| Arquivo | O leitor interpreta o JSON em C. O escritor salva primeiro em um arquivo temporário e só então substitui o original. |
| Entradas seguras | Argon2id deriva a chave a partir da senha. XChaCha20-Poly1305 cifra o valor e permite detectar alterações no conteúdo ou no nome da entrada. |

**Validação no Linux Mint.** O comando `make testes SAN=1` passou nas três etapas: oito casos do dicionário, operações com arquivo e operações com senha.

As medições da tabela hash e a divisão do trabalho estão no [relatório do grupo](RELATORIO.md).

---

<details>
<summary><strong>Guia original do professor · enunciado, etapas e regras</strong></summary>

## Trabalho final de IMD0029: o cofre em `safe.json`

Estrutura de Dados Básicas I · IMD/UFRN · 2026.2 · Prof. Alexandre Varella

Este repositório é o ponto de partida do trabalho final. Ele já traz o contrato do dicionário, os esqueletos dos módulos, a biblioteca de criptografia, o Makefile e os testes de cada etapa. Nenhuma lógica vem pronta: cada função marcada com `TODO` é do grupo.

O enunciado completo (formato do arquivo, códigos de saída, critérios) está em `enunciado.pdf`, distribuído junto com este repositório, assim como as três páginas a seguir. O material de apoio (arquivos em C, JSON à mão, senha sem eco e exemplos de cifrar e decifrar com o Monocypher) está em `apoio.html`. Para escolher a função hash e o tratamento de colisões, use `algoritmos_hash.html` e `cenarios.html`.

## O que o programa faz

`cofre` guarda pares chave e valor num arquivo `safe.json`, na pasta onde roda. Cada execução faz uma operação:

```bash
./cofre --add "chave2" "valor livre"        # imprime: chave2
./cofre --get "chave2"                      # imprime: valor livre
./cofre --set "chave2" "novo valor"         # imprime: chave2
./cofre --remove "chave2"                   # imprime: chave2

./cofre --add --safe "chave1" "segredo"     # pede a senha; imprime: chave1
./cofre --get "chave1"                      # pede a senha; imprime: segredo
```

Só as entradas criadas com `--safe` são cifradas. A senha é digitada a cada operação sobre uma entrada segura, serve para derivar a chave da cifra e **nunca é gravada**. Em `--get`, `--set` e `--remove`, é o próprio arquivo que diz se a entrada é segura.

Códigos de saída: `0` deu certo, `1` argumentos errados, `2` chave repetida (`--add`) ou ausente (os outros), `3` senha incorreta ou entrada adulterada, `4` `safe.json` fora do formato.

## Ambiente

O trabalho roda e é corrigido no **Linux**, com `gcc` e `make`. No Ubuntu ou no Debian:

```bash
sudo apt install build-essential
```

Não é preciso instalar nenhuma biblioteca: o Monocypher já está na pasta `monocypher/` e é compilado junto.

## O que tem aqui

| Arquivo | O que é | Pode mudar? |
|---|---|---|
| `dict.h` | contrato do TAD dicionário (a `struct Entrada` e as funções) | **não** |
| `dict.c` | a tabela hash do grupo (etapa 1) | é o trabalho |
| `arquivo.h`, `arquivo.c` | ler e gravar o `safe.json` (etapa 2) | sim |
| `segredo.h`, `segredo.c` | senha, Argon2id e XChaCha20-Poly1305 (etapa 3) | sim |
| `cofre.c` | o `main`: argumentos, operação, saída (etapas 2 e 3) | é o trabalho |
| `Makefile` | compila e roda os testes | só `MODULOS`, se criar outro `.c` |
| `monocypher/` | biblioteca de criptografia, versão 4.0.2 | **não** |
| `testes/` | os testes das três etapas e as saídas esperadas | **não** |
| `apoio/` | os trechos de código do `apoio.html`, para copiar e adaptar | à vontade |

`arquivo.h` e `segredo.h` são uma sugestão de divisão: o grupo pode mudar essas funções, criar outros módulos ou juntar módulos, desde que o `dict.h` continue igual e os testes passem.

## As etapas

Faça nesta ordem. Cada etapa tem o seu teste, e `make testes` roda as três.

### Etapa 1: o dicionário (`dict.c`)

Implemente todas as funções de `dict.h` com uma **tabela hash própria**: a função hash, o tratamento de colisões (encadeamento ou endereçamento aberto) e o redimensionamento quando o fator de carga passa do limite que o grupo escolher. Remover com endereçamento aberto pede lápide.

```bash
make etapa1          # compila testes/teste_dict.c com o seu dict.c e roda
make etapa1 SAN=1    # o mesmo, com o sanitizer
```

O teste usa só o `dict.h`: dicionário vazio, inserir e trocar, cópia da chave e dos campos, chaves estranhas, 2000 chaves a partir de `dict_criar(4)`, remover metade e buscar todas na mesma execução, encher e esvaziar, e `dict_percorrer`. Cada caso diz `ok` ou `FALHOU`, com o motivo e a linha do teste.

### Etapa 2: o arquivo e o programa, sem cifra (`arquivo.c`, `cofre.c`)

Escreva o leitor e o escritor do `safe.json` (sem biblioteca de JSON) e o `main` com as quatro operações para entradas comuns. O leitor já precisa aceitar entradas seguras no arquivo (os campos `sal` e `nonce`) e gravá-las de volta intactas, mesmo sem saber decifrar.

```bash
make etapa2
```

O teste roda o `cofre` em pastas temporárias e confere a saída padrão e o código de saída de cada comando: as quatro operações, chaves repetidas e ausentes, chaves com espaço, aspas e barras, argumentos errados, arquivos inválidos, um `safe.json` escrito com outra formatação, o arquivo de exemplo do enunciado e 300 chaves.

### Etapa 3: as entradas seguras (`segredo.c`, `cofre.c`)

Peça a senha sem eco, derive a chave com Argon2id (19456 blocos de 1 KiB, 2 passadas, 1 faixa), cifre com XChaCha20-Poly1305 usando o nome da chave como dado associado, e grave `sal`, `nonce` e `valor` em hexadecimal. Sal e nonce novos a cada cifragem, inclusive no `--set`.

```bash
make etapa3
```

O teste começa decifrando a `chave1` do exemplo do enunciado com a senha `abc` (isso confere os parâmetros e o formato), e depois cobre as operações seguras, senhas erradas, senha com espaço, entrada adulterada ou renomeada no arquivo, e confere que nem a senha nem o valor seguro aparecem no `safe.json` e que nenhum sal ou nonce se repete.

### Quando um teste falha

```bash
make testes                 # para na primeira etapa que falhar
make etapa2 SAN=1           # sanitizer: acesso inválido, uso depois do free, vazamento
cat testes/obtida_etapa2.txt
```

As etapas 2 e 3 mostram a diferença entre o esperado (`<`) e o que o programa fez (`>`), e deixam a saída completa em `testes/obtida_etapaN.txt`. Para rodar um caso à mão, numa pasta vazia:

```bash
mkdir /tmp/teste && cd /tmp/teste
~/caminho/do/repositorio/cofre --add login ana; echo "codigo $?"
printf 'minha senha\n' | ~/caminho/do/repositorio/cofre --add --safe banco 1234
```

A senha pode ir pela entrada padrão, como acima: é assim que os testes a mandam. Só a resposta vai para a saída padrão; o `senha: ` e as mensagens de erro vão para a saída de erro.

## Em grupo

O trabalho é feito em grupos de até três pessoas. Uma divisão que funciona:

- cada pessoa conduz uma etapa: o dicionário (`dict.c`), o arquivo e o `main` (`arquivo.c`, `cofre.c`), a cifra (`segredo.c`);
- a etapa 1 vem primeiro para todos, porque as outras usam o dicionário; enquanto ela anda, quem vai conduzir as etapas 2 e 3 lê o `apoio.html` e roda os trechos de `apoio/`;
- quem não está conduzindo revisa o código e roda os testes com `SAN=1`;
- o `RELATORIO.md` é do grupo inteiro e diz quem conduziu cada etapa.

## O que entregar

- O repositório inteiro, com `dict.c`, os módulos do grupo e um `RELATORIO.md` na raiz.
- Antes de compactar: `make clean` (sem executáveis, sem `safe.json`, sem `testes/obtida_*`).
- `make testes` imprime `todas as etapas passaram`, também com `SAN=1`.

O `RELATORIO.md` explica as decisões, com números:

1. A função hash e o porquê, com um experimento nas chaves do grupo (n, m, comparações por busca, maior balde), no estilo do simulador de `cenarios.html`.
2. A estratégia de colisão, o limite do fator de carga e quando a tabela cresce (e encolhe, se encolher).
3. O custo de cada função do `dict.h` e de cada operação do `cofre`, contando carregar e gravar o arquivo inteiro.
4. De onde vêm os bytes aleatórios e como a senha é protegida na memória.
5. O que o `safe.json` revela a quem o abre sem a senha (as chaves, o tamanho de cada valor) e o que mudaria para esconder.
6. Quem conduziu cada etapa e como o grupo dividiu e revisou o trabalho.

## Regras

- Não altere `dict.h`, `monocypher/` nem `testes/`. A correção roda os testes originais.
- Nenhuma biblioteca além da libc e do Monocypher: sem biblioteca de JSON, sem `rand()` para criptografia.
- A senha não vai para o arquivo, para a tela nem para um `printf` de depuração.
- O código compila sem aviso com `-Wall -Wextra -std=c11`.

</details>
