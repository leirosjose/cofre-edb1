# Relatório: o cofre em `safe.json`

IMD0029 · Estrutura de Dados Básicas I · 2026.2 · Prof. Alexandre Varella

**Grupo:** Fabrício Erick Silva Santos, Gabriel Vitor Pereira dos Santos e José Ricardo Pereira Leiros Cunha

---

## 1. Função hash

Usamos a **djb2**: começa em 5381 e, para cada letra da chave, faz `h = h * 33 + letra`. Como o valor anterior é multiplicado antes de somar a próxima letra, a ordem importa: `"ab"` e `"ba"` dão resultados diferentes, o que não acontece numa soma simples. O balde é `h % m`. Escolhemos a djb2 por ser curta, fácil de explicar e, no experimento abaixo, ficar perto de uma hash ideal.

**Experimento** (`experimento/experimento_hash.c`, roda com `gcc -Wall -Wextra -std=c11 experimento/experimento_hash.c -o /tmp/exp && /tmp/exp`): simulamos a mesma tabela do `dict.c` com três funções hash em dois conjuntos de chaves: 60 nomes de serviços que o grupo guardaria e as 2000 chaves do teste da etapa 1.

| chaves | hash | n | m | comparações por busca | maior balde |
|---|---|---|---|---|---|
| do grupo | soma dos bytes | 60 | 128 | 1,18 | 3 |
| do grupo | **djb2** | 60 | 128 | 1,18 | 3 |
| do grupo | FNV-1a | 60 | 128 | 1,33 | 3 |
| servico0000..1999 | soma dos bytes | 2000 | 4096 | 55,50 | 150 |
| servico0000..1999 | **djb2** | 2000 | 4096 | 1,45 | 3 |
| servico0000..1999 | FNV-1a | 2000 | 4096 | 1,23 | 3 |

Numa hash ideal, uma busca custa em média ~1 + carga/2 ≈ 1,25 comparações.

- A **soma dos bytes** quebra quando as chaves seguem um padrão: nas 2000 chaves do teste, uma lista chega a 150 nós e cada busca custa 55 comparações.
- **djb2 e FNV-1a** ficam perto do ideal. Nas 2000 chaves a FNV-1a foi um pouco melhor (1,23 contra 1,45), mas a diferença é de menos de meia comparação por busca e a djb2 é bem mais simples, então ficamos com ela.
- Nas 60 chaves do grupo as três praticamente empatam: com poucas chaves, a diferença é acaso.

---

## 2. Colisões e limite de carga

- **Encadeamento:** cada balde é uma lista ligada. Escolhemos porque a remoção é só tirar o nó da lista, sem precisar de lápide, como no endereçamento aberto.
- **Limite de carga 0,75:** antes de inserir uma chave nova, se `(n+1)/m > 0,75`, a tabela **dobra** e cada nó é movido para o seu novo balde. Os nós só mudam de lista, não são copiados. Com 0,75 cada lista tem menos de um nó em média.
- **Começa com 8 baldes** e **não encolhe**. O cofre faz uma operação e fecha, então encolher não economizaria nada.

---

## 3. Custo das operações

n = pares, m = baldes, T = tamanho do `safe.json`. No cofre, m = O(n), porque a tabela é montada do zero a cada execução.

| `dict.h` | médio | pior caso |
|---|---|---|
| `criar` | O(m) | O(m) |
| `destruir` / `percorrer` | O(n + m) | O(n + m) |
| `buscar` / `remover` | O(1) | O(n), todas as chaves no mesmo balde |
| `inserir` | O(1) amortizado | O(n), quando a tabela dobra |
| `tamanho` / `carga` | O(1) | O(1) |

O `inserir` é O(1) amortizado porque, somando todas as vezes que a tabela dobra (8 + 16 + ... + m), o total é menor que 2m.

**No cofre**, toda execução carrega o arquivo inteiro, faz a operação e grava o arquivo inteiro de volta se algo mudou:

| operação | custo |
|---|---|
| `--get` | O(T) para carregar + O(1) para buscar |
| `--add`, `--set`, `--remove` | O(T) para carregar + O(1) + O(T) para gravar |
| entrada segura | + Argon2id, que é constante mas lento de propósito (19 MiB, 2 passadas) |

Então o que pesa é ler e gravar o arquivo e o Argon2id, não a tabela. A hash boa importa no **carregamento**: com a soma dos bytes, inserir as n chaves viraria O(n²).

---

## 4. Bytes aleatórios e senha

- Sal (16 bytes) e nonce (24 bytes) vêm do `getrandom`, o gerador criptográfico do kernel, e são **novos a cada cifragem**, inclusive no `--set`. Nunca usamos `rand()`, que é previsível.
- A senha **nunca é gravada**: o cofre sabe se ela está certa tentando decifrar (a tag não confere → código 3).
- A senha, a chave derivada e o texto decifrado passam por `crypto_wipe` depois do uso.

---

## 5. O que o `safe.json` revela sem a senha

Ele revela os **nomes de todas as chaves**, **quais são seguras** e o **tamanho de cada segredo** (o `valor` tem 2 × (tamanho + 16) dígitos hex).

Para um trabalho didático é aceitável, porque o conteúdo continua protegido. Num cofre de verdade não seria: só o nome `"nubank"` já entrega informação. Para esconder, daria para **cifrar o arquivo inteiro** com uma senha mestra, como fazem os gerenciadores de senha, e **completar os valores até um tamanho fixo** antes de cifrar.

---

## 6. Divisão do trabalho

Divisão combinada pelo grupo. A implementação das etapas 2 e 3 teve auxílio de IA. Gabriel revisou as três etapas e executou `make testes SAN=1` no Linux Mint. O dicionário passou nos oito casos da etapa 1, e todos os casos das etapas 2 e 3 passaram.

| etapa | conduziu | revisou |
|---|---|---|
| 1 · `dict.c` e experimento | José Ricardo | Gabriel |
| 2 · `arquivo.c` e `main` | Gabriel | Gabriel |
| 3 · `segredo.c` e `main` | Fabrício (responsável pela etapa); Gabriel (integração) | Gabriel |
