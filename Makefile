CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -Iinclude

ifeq ($(OS),Windows_NT)
    PROGRAMA = corretor.exe
else
    PROGRAMA = corretor
endif

FONTES = src/main.c src/correcao.c src/texto.c src/analise.c src/dicionario.c
CABECALHOS = $(wildcard include/*.h)

$(PROGRAMA): $(FONTES) $(CABECALHOS)
	$(CC) $(CFLAGS) $(FONTES) -o $(PROGRAMA)

run: $(PROGRAMA)
	./$(PROGRAMA)

clean:
	rm -f $(PROGRAMA)

.PHONY: run clean