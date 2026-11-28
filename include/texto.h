#ifndef TEXTO_H
#define TEXTO_H

#include "tipos.h" 

int carregar_texto(Texto *texto, const char *caminho); //funcao responsavel por carregar o arquivo

void visualizar_texto(const Texto *texto); //funcao que mostra o texto carregado

size_t contar_palavras_texto(Texto *texto); //funcao que conta e armazena o numero de palavras

int eh_caractere_palavra(unsigned char caractere); //funcao compartilhada para identificar caracteres de uma palavra

size_t buscar_palavra_texto(const Texto *texto, const char *palavra); //funcao que busca uma palavra e apresenta suas ocorrencias

int salvar_texto_corrigido(const Texto *texto, const char *caminho_saida); //funcao que salva o texto corrigido em um novo arquivo

void liberar_texto(Texto *texto); //funcao que libera a memoria utilizada pelo texto

#endif