#ifndef CORRECAO_H
#define CORRECAO_H

#include "tipos.h"

#define ARQUIVO_DICIONARIO "dados/dicionario.txt"

// Funcoes do menu principal
void exibir_menu(void);
int ler_opcao(void);
int ler_linha(char *entrada, size_t tamanho);
int ler_palavra(char *palavra, size_t tamanho);

// Carregamento dos dados iniciais
int carregar_dados_iniciais(Texto *texto, Dicionario *dicionario);

// Funcoes responsaveis pela correcao do texto
void menu_correcoes(Texto *texto, Dicionario *dicionario, ListaOcorrencias *ocorrencias, ListaCorrecoes *correcoes);
void corrigir_manualmente(Texto *texto);
void corrigir_automaticamente(Texto *texto, Dicionario *dicionario, ListaOcorrencias *ocorrencias);
void corrigir_palavra_com_sugestoes(Texto *texto, Dicionario *dicionario);
void processar_correcoes(Texto *texto, Dicionario *dicionario, ListaOcorrencias *ocorrencias, ListaCorrecoes *correcoes);
int aplicar_correcao(Texto *texto, const Correcao *correcao);
int adicionar_erro_ao_dicionario(Dicionario *dicionario, const char *palavra);

// Funcoes responsaveis pelo historico
void inicializar_historico(void);
void listar_historico(void);
void liberar_historico(void);

// Liberacao da memoria utilizada pelo programa
void liberar_memoria_geral(Texto *texto, Dicionario *dicionario, ListaOcorrencias *ocorrencias, ListaCorrecoes *correcoes);

#endif