CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -Iinclude

PROGRAMA = corretor

FONTES = src/main.c src/correcao.c src/texto.c src/analise.c src/dicionario.c

CABECALHOS = include/tipos.h include/correcao.h include/texto.h include/analise.h include/dicionario.h

$(PROGRAMA): $(FONTES) $(CABECALHOS)
	$(CC) $(CFLAGS) $(FONTES) -o $(PROGRAMA)

run: $(PROGRAMA)
	./$(PROGRAMA)

clean:
	rm -f $(PROGRAMA)

.PHONY: run clean