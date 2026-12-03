# Makefile do cofre (trabalho final de IMD0029). Roda no Linux.
#
#   make                 compila ./cofre
#   make etapa1          compila e roda testes/teste_dict.c (dict.c)
#   make etapa2          roda testes/etapa2.sh (arquivo.c e cofre.c)
#   make etapa3          roda testes/etapa3.sh (segredo.c e cofre.c)
#   make testes          as três etapas, nesta ordem
#   make ... SAN=1       liga o sanitizer (acesso inválido e vazamento)
#   make clean           apaga o que foi gerado
#
# Se o grupo criar outro módulo, acrescente o .c em MODULOS.

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -Imonocypher
ifdef SAN
  CFLAGS += -g -fsanitize=address,undefined
endif

MODULOS = cofre.c dict.c arquivo.c segredo.c apoio/cripto.c apoio/hex.c apoio/aleatorio.c
CRIPTO  = monocypher/monocypher.c

# cofre e teste_dict recompilam sempre: trocar SAN=1 não pede make clean
cofre:
	$(CC) $(CFLAGS) $(MODULOS) $(CRIPTO) -o cofre

teste_dict:
	$(CC) $(CFLAGS) -I. testes/teste_dict.c dict.c -o teste_dict

etapa1: teste_dict
	./teste_dict

etapa2: cofre
	bash testes/etapa2.sh

etapa3: cofre
	bash testes/etapa3.sh

testes: etapa1 etapa2 etapa3
	@echo "todas as etapas passaram"

clean:
	rm -rf cofre teste_dict safe.json safe.json.tmp \
	       testes/obtida_etapa*.txt testes/tmp_etapa*

.PHONY: cofre teste_dict etapa1 etapa2 etapa3 testes clean
