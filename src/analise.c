#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include "analise.h"
#include "texto.h"
#include "dicionario.h"

// Encontra a proxima palavra do texto
int proxima_palavra(const char *texto, size_t *posicao, char *palavra, size_t tamanho){
    size_t i = 0;
    if(texto == NULL || posicao == NULL || palavra == NULL || tamanho == 0)
        return 0;

    // Ignora os separadores
    while(texto[*posicao] != '\0' && !eh_caractere_palavra((unsigned char)texto[*posicao]))
        (*posicao)++;

    if(texto[*posicao] == '\0'){
        palavra[0] = '\0';
        return 0;
    }

    while(texto[*posicao] != '\0' && eh_caractere_palavra((unsigned char)texto[*posicao])){
        if(i < tamanho - 1){
            palavra[i] = texto[*posicao];
            i++;
        }
        (*posicao)++;
    }
    palavra[i] = '\0';
    return 1;
}

// Converte letras maiusculas para minusculas
void converter_para_minuscula(char *palavra){
    int i = 0;
    if(palavra == NULL)
        return;

    while(palavra[i] != '\0'){
        if(palavra[i] >= 'A' && palavra[i] <= 'Z'){
            palavra[i] += 'a' - 'A';
        }
        else if((unsigned char)palavra[i] == 0xC3){
            // Trata letras acentuadas em UTF-8
            unsigned char letra = palavra[i + 1];
            if(letra >= 0x80 && letra <= 0x9E && letra != 0x97)
                palavra[i + 1] = letra + 32;
            if(letra != 0)
                i++;
        }
        i++;
    }
}

// Retorna 1 se encontrar, 0 se nao encontrar e -1 em caso de erro
int verificar_palavra(const Dicionario *dic, const char *palavra){
    if(dic == NULL || dic->palavras == NULL || palavra == NULL)
        return -1;
    if(palavra[0] == '\0' || strlen(palavra) >= TAM_PALAVRA)
        return -1;

    int resultado = buscar_palavra_dicionario(dic, palavra);
    return resultado >= 0;
}

int minimo_de_tres(int a, int b, int c){
    int menor = a;
    if(b < menor)
        menor = b;
    if(c < menor)
        menor = c;
    return menor;
}

// Trata letras acentuadas como um unico caractere
static int converter_utf8(const char *palavra, int *letras){
    int i = 0, j = 0;

    while(palavra[i] != '\0'){
        unsigned char c = palavra[i];
        if(c == 0xC3 && (unsigned char)palavra[i + 1] >= 0x80 && (unsigned char)palavra[i + 1] <= 0xBF){
            letras[j] = ((c & 0x1F) << 6) | (palavra[i + 1] & 0x3F);
            i += 2;
        }
        else{
            letras[j] = c;
            i++;
        }
        j++;
    }
    return j;
}

// Calcula Levenshtein usando apenas duas linhas da matriz
static int distancia_limitada(const int *letras1, int m, const int *letras2, int n, int limite){
    if(abs(m - n) >= limite)
        return limite;

    int linha1[TAM_PALAVRA];
    int linha2[TAM_PALAVRA];
    int *anterior = linha1;
    int *atual = linha2;

    for(int j = 0; j <= n; j++)
        anterior[j] = j;

    for(int i = 1; i <= m; i++){
        atual[0] = i;
        int menor_linha = i;

        for(int j = 1; j <= n; j++){
            int custo = letras1[i - 1] != letras2[j - 1];

            // Menor custo entre remover, inserir e substituir
            atual[j] = minimo_de_tres(anterior[j] + 1, atual[j - 1] + 1, anterior[j - 1] + custo);

            if(atual[j] < menor_linha)
                menor_linha = atual[j];
        }

        // Interrompe calculos que nao podem melhorar as sugestoes
        if(menor_linha >= limite)
            return limite;

        int *temp = anterior;
        anterior = atual;
        atual = temp;
    }

    if(anterior[n] < limite)
        return anterior[n];

    return limite;
}

// Calcula a distancia entre duas palavras
int calcular_levenshtein(const char *palavra1, const char *palavra2){
    if(palavra1 == NULL || palavra2 == NULL)
        return -1;
    if(strlen(palavra1) >= TAM_PALAVRA || strlen(palavra2) >= TAM_PALAVRA)
        return -1;

    int letras1[TAM_PALAVRA];
    int letras2[TAM_PALAVRA];
    int m = converter_utf8(palavra1, letras1);
    int n = converter_utf8(palavra2, letras2);

    return distancia_limitada(letras1, m, letras2, n, INT_MAX);
}

// Encontra as cinco palavras mais parecidas
void gerar_sugestoes(Ocorrencia *oc, const Dicionario *dic){
    if(oc == NULL)
        return;

    oc->quantidade_sugestoes = 0;
    if(dic == NULL || dic->palavras == NULL)
        return;

    char palavra_busca[TAM_PALAVRA];
    strcpy(palavra_busca, oc->palavra);
    converter_para_minuscula(palavra_busca);

    int letras_busca[TAM_PALAVRA];
    int letras_dicionario[TAM_PALAVRA];
    int m = converter_utf8(palavra_busca, letras_busca);
    int limite = INT_MAX;
    int maior = 0;

    for(int i = 0; i < dic->quantidade; i++){
        if(strlen(dic->palavras[i]) >= TAM_PALAVRA)
            continue;

        char palavra_dicionario[TAM_PALAVRA];
        strcpy(palavra_dicionario, dic->palavras[i]);
        converter_para_minuscula(palavra_dicionario);

        int n = converter_utf8(palavra_dicionario, letras_dicionario);

        // Descarta palavras pela diferenca de comprimento
        if(abs(m - n) >= limite)
            continue;

        int distancia = distancia_limitada(letras_busca, m, letras_dicionario, n, limite);

        // Ignora a propria palavra e sugestoes piores
        if(distancia <= 0 || distancia >= limite)
            continue;

        if(oc->quantidade_sugestoes < MAX_SUGESTOES){
            int j = (int)oc->quantidade_sugestoes;
            strcpy(oc->sugestoes[j], dic->palavras[i]);
            oc->distancias[j] = distancia;
            oc->quantidade_sugestoes++;
        }
        else{
            strcpy(oc->sugestoes[maior], dic->palavras[i]);
            oc->distancias[maior] = distancia;
        }

        if(oc->quantidade_sugestoes == MAX_SUGESTOES){
            maior = 0;

            // Encontra a pior sugestao armazenada
            for(int j = 1; j < MAX_SUGESTOES; j++){
                if(oc->distancias[j] > oc->distancias[maior])
                    maior = j;
            }

            limite = oc->distancias[maior];

            if(limite == 1)
                break;
        }
    }
    ordenar_sugestoes(oc);
}

// Ordena as sugestoes por distancia usando Bubble Sort
void ordenar_sugestoes(Ocorrencia *oc){
    if(oc == NULL)
        return;
    if(oc->quantidade_sugestoes < 2 || oc->quantidade_sugestoes > MAX_SUGESTOES)
        return;

    int quantidade = (int)oc->quantidade_sugestoes;
    int temp_distancia;
    char temp_palavra[TAM_PALAVRA];

    for(int i = 0; i < quantidade - 1; i++){
        for(int j = 0; j < quantidade - i - 1; j++){
            if(oc->distancias[j] > oc->distancias[j + 1]){
                temp_distancia = oc->distancias[j];
                oc->distancias[j] = oc->distancias[j + 1];
                oc->distancias[j + 1] = temp_distancia;

                strcpy(temp_palavra, oc->sugestoes[j]);
                strcpy(oc->sugestoes[j], oc->sugestoes[j + 1]);
                strcpy(oc->sugestoes[j + 1], temp_palavra);
            }
        }
    }
}

void exibir_sugestoes(const Ocorrencia *oc){
    if(oc == NULL)
        return;

    printf("\nPalavra: %s\n", oc->palavra);

    if(oc->quantidade_sugestoes == 0){
        printf("Nenhuma sugestao encontrada.\n");
        return;
    }

    printf("Sugestoes de correcao:\n");

    for(int i = 0; i < MAX_SUGESTOES && (size_t)i < oc->quantidade_sugestoes; i++)
        printf("%d. %s - Distancia: %d\n", i + 1, oc->sugestoes[i], oc->distancias[i]);
}

void listar_ocorrencias(const ListaOcorrencias *ocorrencias){
    if(ocorrencias == NULL || ocorrencias->itens == NULL || ocorrencias->quantidade == 0){
        printf("Nenhuma ocorrencia encontrada.\n");
        return;
    }

    printf("\nPalavras nao reconhecidas:\n");

    for(size_t i = 0; i < ocorrencias->quantidade; i++)
        printf("%zu. %s - Posicao: %zu\n", i + 1, ocorrencias->itens[i].palavra, ocorrencias->itens[i].posicao);

    printf("\nTotal de ocorrencias: %zu\n", ocorrencias->quantidade);
}

// Armazena as palavras que nao existem no dicionario
int verificar_ortografia(const Texto *texto, const Dicionario *dic, ListaOcorrencias *ocorrencias){
    size_t posicao = 0, inicio;
    int resultado;
    char palavra[TAM_PALAVRA];
    Ocorrencia *temp;

    if(texto == NULL || texto->conteudo == NULL || ocorrencias == NULL)
        return 0;

    if(dic == NULL || dic->palavras == NULL){
        printf("\nDicionario nao carregado.\n");
        return 0;
    }

    liberar_ocorrencias(ocorrencias);

    while(proxima_palavra(texto->conteudo, &posicao, palavra, TAM_PALAVRA)){
        inicio = posicao;

        // Encontra o inicio da palavra
        while(inicio > 0 && eh_caractere_palavra((unsigned char)texto->conteudo[inicio - 1]))
            inicio--;

        if(posicao - inicio >= TAM_PALAVRA){
            printf("Aviso: palavra muito longa na posicao %zu.\n", inicio);
            continue;
        }

        resultado = verificar_palavra(dic, palavra);

        if(resultado == -1){
            liberar_ocorrencias(ocorrencias);
            return 0;
        }

        if(resultado == 0){
            // Aumenta a lista quando a capacidade for atingida
            if(ocorrencias->quantidade == ocorrencias->capacidade){
                if(ocorrencias->capacidade > SIZE_MAX / 2){
                    liberar_ocorrencias(ocorrencias);
                    return 0;
                }

                size_t nova_capacidade = ocorrencias->capacidade == 0 ? 4 : ocorrencias->capacidade * 2;

                if(nova_capacidade > SIZE_MAX / sizeof(Ocorrencia)){
                    liberar_ocorrencias(ocorrencias);
                    return 0;
                }

                temp = realloc(ocorrencias->itens, nova_capacidade * sizeof(Ocorrencia));

                if(temp == NULL){
                    liberar_ocorrencias(ocorrencias);
                    return 0;
                }

                ocorrencias->itens = temp;
                ocorrencias->capacidade = nova_capacidade;
            }

            Ocorrencia *nova = &ocorrencias->itens[ocorrencias->quantidade];
            memset(nova, 0, sizeof(Ocorrencia));
            strcpy(nova->palavra, palavra);
            nova->posicao = inicio;
            nova->status = PENDENTE;
            ocorrencias->quantidade++;
        }
    }
    return 1;
}

void liberar_ocorrencias(ListaOcorrencias *ocorrencias){
    if(ocorrencias == NULL)
        return;

    free(ocorrencias->itens);
    ocorrencias->itens = NULL;
    ocorrencias->quantidade = 0;
    ocorrencias->capacidade = 0;
}