# comum.sh: funções usadas por etapa2.sh e etapa3.sh. Não edite.
#
# Cada caso roda o cofre numa pasta temporária, grava a saída padrão e o
# código de saída em testes/obtida_etapaN.txt e, no fim, compara com
# testes/esperadas/etapaN.txt. A saída de erro (o "senha: " e as
# mensagens de erro) não entra na comparação. A senha vai pela entrada
# padrão, como se alguém digitasse e apertasse Enter.

TESTES="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RAIZ="$(cd "$TESTES/.." && pwd)"
COFRE="${COFRE:-$RAIZ/cofre}"
DADOS="$TESTES/dados"

S1="minha senha forte"
S2="outra senha"

# iniciar N: prepara a etapa N
iniciar() {
    ETAPA="$1"
    if [ ! -x "$COFRE" ]; then
        echo "não achei o executável $COFRE: rode make antes" >&2
        exit 1
    fi
    TMP="$TESTES/tmp_etapa$ETAPA"
    OBTIDA="$TESTES/obtida_etapa$ETAPA.txt"
    ESPERADA="$TESTES/esperadas/etapa$ETAPA.txt"
    rm -rf "$TMP"
    mkdir -p "$TMP"
    : > "$OBTIDA"
}

# pasta NOME: troca de cofre (cada pasta começa sem safe.json)
pasta() {
    mkdir -p "$TMP/$1"
    cd "$TMP/$1" || exit 1
    echo "" >> "$OBTIDA"
    echo "== cofre $1 ==" >> "$OBTIDA"
}

# caso SENHA ARG...: roda o cofre; SENHA "-" quer dizer sem senha
caso() {
    local senha="$1"
    shift
    {
        printf '$ cofre'
        [ $# -eq 0 ] || printf ' [%s]' "$@"
        [ "$senha" = "-" ] || printf '   (senha: %s)' "$senha"
        echo
    } >> "$OBTIDA"
    if [ "$senha" = "-" ]; then
        timeout 20 "$COFRE" "$@" < /dev/null >> "$OBTIDA" 2> /dev/null
    else
        printf '%s\n' "$senha" | timeout 20 "$COFRE" "$@" \
            >> "$OBTIDA" 2> /dev/null
    fi
    echo "(codigo $?)" >> "$OBTIDA"
}

# confere DESCRIÇÃO COMANDO...: registra se o comando deu certo
confere() {
    local descricao="$1"
    shift
    if "$@" > /dev/null 2>&1; then
        echo "confere: $descricao: ok" >> "$OBTIDA"
    else
        echo "confere: $descricao: FALHOU" >> "$OBTIDA"
    fi
}
nao() { ! "$@"; }

# terminar: compara com a esperada e sai com 0 (passou) ou 1
terminar() {
    cd "$RAIZ" || exit 1
    rm -rf "$TMP"
    if [ ! -f "$ESPERADA" ]; then
        echo "etapa $ETAPA: falta $ESPERADA" >&2
        exit 1
    fi
    if diff "$ESPERADA" "$OBTIDA" > /dev/null; then
        echo "etapa $ETAPA: OK, todos os casos passaram"
        exit 0
    fi
    echo "etapa $ETAPA: FALHOU. Diferenças (< esperado, > obtido):"
    diff "$ESPERADA" "$OBTIDA"
    echo "etapa $ETAPA: saída completa em ${OBTIDA#$RAIZ/}"
    exit 1
}
