#!/usr/bin/env bash
# etapa2.sh: o cofre sem cifra (arquivo.c e cofre.c). Não edite.
#   make etapa2          ou   bash testes/etapa2.sh
. "$(dirname "$0")/comum.sh"
iniciar 2

# ---------------------------------------------------------------- 1
pasta 1_operacoes
caso - --get chave2
caso - --add chave2 "valor livre"
caso - --get chave2
caso - --set chave2 "novo valor livre"
caso - --get chave2
caso - --add outra "segunda entrada"
caso - --remove chave2
caso - --get chave2
caso - --get outra
confere "safe.json existe depois das operacoes" test -f safe.json
confere "nao sobrou safe.json.tmp" test ! -e safe.json.tmp

# ---------------------------------------------------------------- 2
pasta 2_chaves
caso - --add login "ana"
caso - --add login "bia"
caso - --get login
caso - --set inexistente "x"
caso - --remove inexistente
caso - --add "conta do banco" "agencia 1234"
caso - --get "conta do banco"
caso - --add citacao 'disse "oi", {ok}: \o/'
caso - --get citacao
caso - --add 'chave "com" aspas' 'valor\com\barras'
caso - --get 'chave "com" aspas'
caso - --add vazio ""
caso - --get vazio
caso - --get login

# ---------------------------------------------------------------- 3
pasta 3_uso
caso -
caso - --get
caso - --get a b
caso - --add so_chave
caso - --add a b c
caso - --set so_chave
caso - --remove
caso - --apagar x
caso - get x

# ---------------------------------------------------------------- 4
pasta 4_arquivo
printf '{ "x": {"safe": false, "valor": "sem fim"' > safe.json
caso - --get x
printf 'isto nao e json\n' > safe.json
caso - --add y "z"
confere "arquivo invalido nao e sobrescrito" grep -q "isto nao e json" safe.json
printf '{ "x": {"valor": "sem safe"} }\n' > safe.json
caso - --get x
printf '{ "x": {"safe": false, "valor": "a"} } lixo\n' > safe.json
caso - --get x
printf '{}\n' > safe.json
caso - --get x
caso - --add x "agora sim"
caso - --get x
printf '\n  {\n\t"b" :{ "valor":"dois","safe" :false } ,\n "a": {"safe":false,"valor":"um"}\n}\n\n' > safe.json
caso - --get a
caso - --get b

# ---------------------------------------------------------------- 5
pasta 5_entrada_segura_intacta
cp "$DADOS/safe_exemplo.json" safe.json
caso - --get chave2
caso - --add chave3 "terceira"
confere "o sal da chave1 continua no arquivo" grep -q 901d8d8aa295faa4ffdb1e5ee5a86d5f safe.json
confere "o nonce da chave1 continua no arquivo" grep -q 32f32549a97a2f3bbd452b099e7a11533d63152df378d687 safe.json
confere "o valor da chave1 continua no arquivo" grep -q 93483263b3d1a102519f9d4a3480c8053fcf997843c6a8 safe.json
caso - --remove chave2
caso - --get chave3

# ---------------------------------------------------------------- 6
pasta 6_volume
falhas=0
for i in $(seq 1 300); do
    timeout 20 "$COFRE" --add "k$i" "valor $i" < /dev/null > /dev/null 2>&1 \
        || falhas=$((falhas + 1))
done
echo "300 insercoes, $falhas falhas" >> "$OBTIDA"
falhas=0
for i in $(seq 2 2 300); do
    timeout 20 "$COFRE" --remove "k$i" < /dev/null > /dev/null 2>&1 \
        || falhas=$((falhas + 1))
done
echo "150 remocoes, $falhas falhas" >> "$OBTIDA"
achados=0
for i in $(seq 1 300); do
    if [ "$(timeout 20 "$COFRE" --get "k$i" < /dev/null 2> /dev/null)" = "valor $i" ]; then
        achados=$((achados + 1))
    fi
done
echo "$achados chaves encontradas (esperado: as 150 impares)" >> "$OBTIDA"
caso - --get k1
caso - --get k2
caso - --get k299
caso - --add k2 "voltou"
caso - --get k2

terminar
