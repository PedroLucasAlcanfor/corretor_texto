#ifndef ANALISE_H
#define ANALISE_H

#include "tipos.h"

// Separacao e conversao de palavras
int proxima_palavra(const char *texto, size_t *posicao, char *palavra, size_t tamanho);

void converter_para_minuscula(char *palavra);

// Verificacao ortografica
int verificar_palavra(const Dicionario *dic, const char *palavra);

int verificar_ortografia(const Texto *texto, const Dicionario *dic, ListaOcorrencias *ocorrencias);

// Calculo da distancia entre palavras
int minimo_de_tres(int a, int b, int c);

int calcular_levenshtein(const char *palavra1, const char *palavra2);

// Geracao e ordenacao de sugestoes
void gerar_sugestoes(Ocorrencia *oc, const Dicionario *dic);

void ordenar_sugestoes(Ocorrencia *oc);

// Exibicao dos resultados
void exibir_sugestoes(const Ocorrencia *oc);

void listar_ocorrencias(const ListaOcorrencias *ocorrencias);

// Liberacao da memoria utilizada pelas ocorrencias
void liberar_ocorrencias(ListaOcorrencias *ocorrencias);

#endif