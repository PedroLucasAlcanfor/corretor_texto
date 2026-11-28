
#ifndef DICIONARIO_H
#define DICIONARIO_H

#include "tipos.h"

/* Carregamento e armazenamento */
int carregar_dicionario(Dicionario *dic, const char *arquivo);
int salvar_dicionario(const Dicionario *dic, const char *arquivo);

/* Busca e manipulacao */
int buscar_palavra_dicionario(const Dicionario *dic, const char *palavra);
int adicionar_palavra_dicionario(Dicionario *dic, const char *palavra);
int remover_palavra_dicionario(Dicionario *dic, const char *palavra);

/* Ordenacao e listagem */
int ordenar_dicionario(Dicionario *dic);
void listar_dicionario(const Dicionario *dic);

/* Gerenciamento de memoria */
int aumentar_capacidade_dicionario(Dicionario *dic);
void liberar_dicionario(Dicionario *dic);

#endif
