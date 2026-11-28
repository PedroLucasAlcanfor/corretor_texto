// Responsavel por armazenar as constantes e estruturas de dados compartilhadas entre os modulos do projeto

#ifndef TIPOS_H
#define TIPOS_H

#include <stddef.h>

#define TAM_PALAVRA 128
#define MAX_SUGESTOES 5

/* Estrutura do dicionario */
typedef struct {
    char (*palavras)[TAM_PALAVRA];
    int quantidade;
    int capacidade;
} Dicionario;

typedef struct {
    char *nome_arquivo;
    char *conteudo;
    size_t tamanho;
    size_t quantidade_palavras;
} Texto;

typedef enum {
    PENDENTE,
    CORRIGIDA,
    IGNORADA,
    ADICIONADA_DICIONARIO
} StatusOcorrencia;

typedef struct {
    char palavra[TAM_PALAVRA];
    size_t posicao;
    char sugestoes[MAX_SUGESTOES][TAM_PALAVRA];
    int distancias[MAX_SUGESTOES];
    size_t quantidade_sugestoes;
    StatusOcorrencia status;
} Ocorrencia;

typedef struct {
    char *palavra_original;
    char *palavra_nova;
    size_t posicao;
    char *nome_arquivo;
} Correcao;

typedef struct {
    Correcao *itens;
    size_t quantidade;
    size_t capacidade;
} ListaCorrecoes;

typedef struct {
    Ocorrencia *itens;
    size_t quantidade;
    size_t capacidade;
} ListaOcorrencias;

#endif