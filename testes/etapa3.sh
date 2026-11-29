#!/usr/bin/env bash
# etapa3.sh: as entradas seguras (segredo.c e cofre.c). Não edite.
#   make etapa3          ou   bash testes/etapa3.sh
. "$(dirname "$0")/comum.sh"
iniciar 3

# hex_repetido: algum sal, nonce ou valor cifrado aparece duas vezes?
hex_repetido() {
    [ -n "$(grep -oE '[0-9a-f]{32,}' safe.json 2> /dev/null | sort | uniq -d)" ]
}

# trocar_hex: muda o primeiro dígito do único valor cifrado do arquivo
trocar_hex() {
    sed -E -e 's/("valor"[[:space:]]*:[[:space:]]*")a/\1b/' -e t \
           -e 's/("valor"[[:space:]]*:[[:space:]]*")[0-9b-f]/\1a/' \
           safe.json > safe.tmp 2> /dev/null && mv safe.tmp safe.json
}

# ---------------------------------------------------------------- 1
pasta 1_exemplo_do_enunciado
cp "$DADOS/safe_exemplo.json" safe.json
caso "abc" --get chave1
caso "abd" --get chave1
caso - --get chave2

# ---------------------------------------------------------------- 2
pasta 2_operacoes
caso "$S1" --add --safe chave1 "segredo do banco"
caso "$S1" --get chave1
caso "$S1" --set chave1 "novo segredo"
caso "$S1" --get chave1
caso - --add chave2 "valor livre"
caso - --get chave2
caso "$S1" --remove chave1
caso - --get chave1
caso - --get chave2

# ---------------------------------------------------------------- 3
pasta 3_senha
caso "$S1" --add --safe email "correio#2026"
caso "$S2" --add --safe wifi "rede da casa"
caso "$S2" --get email
caso "minha senha fraca" --get email
caso "$S1" --get email
caso "$S1" --get wifi
caso "$S2" --get wifi
caso "$S2" --set email "trocada sem senha"
caso "$S1" --get email
caso "$S2" --remove email
caso "$S1" --get email
confere "o arquivo nao guarda as senhas" nao grep -qF -e "$S1" -e "$S2" safe.json
confere "o arquivo nao guarda os valores seguros" nao grep -qF -e "correio#2026" -e "rede da casa" safe.json
caso "$S1" --add --safe email2 "correio#2026"
confere "sal, nonce e cifrado nunca se repetem" nao hex_repetido

# ---------------------------------------------------------------- 4
pasta 4_chaves_e_uso
caso - --add login "ana"
caso "$S1" --add --safe login "carla"
caso - --get login
caso - --add --safe so_chave
caso "$S1" --add --safe "conta do banco" 'disse "oi" \o/'
caso "$S1" --get "conta do banco"

# ---------------------------------------------------------------- 5
pasta 5_adulterado
caso "$S1" --add --safe banco "senha do internet banking"
grep -oE '[0-9a-f]{32,}' safe.json 2> /dev/null | sort > antes.txt
caso "$S1" --set banco "senha nova do banco"
grep -oE '[0-9a-f]{32,}' safe.json 2> /dev/null | sort > depois.txt
confere "set troca o sal, o nonce e o cifrado" test -z "$(comm -12 antes.txt depois.txt)"
cp safe.json original.json 2> /dev/null
trocar_hex
caso "$S1" --get banco
sed 's/"banco"/"banca"/' original.json > safe.json 2> /dev/null
caso "$S1" --get banca
cp original.json safe.json 2> /dev/null
caso "$S1" --get banco

terminar
