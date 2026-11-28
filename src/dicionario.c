#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdint.h>
#include "dicionario.h"

#define CAPACIDADE_INICIAL 1024

// Reserva a memoria inicial do dicionario
static int inicializar_dicionario(Dicionario *dic){
    dic->quantidade = 0;
    dic->capacidade = 0;
    dic->palavras = malloc(CAPACIDADE_INICIAL * sizeof(*dic->palavras));

    if(dic->palavras == NULL)
        return 0;

    dic->capacidade = CAPACIDADE_INICIAL;
    return 1;
}

// Dobra a capacidade do dicionario
int aumentar_capacidade_dicionario(Dicionario *dic){
    if(dic == NULL)
        return 0;

    if(dic->capacidade < 0 || dic->capacidade > INT_MAX / 2)
        return 0;

    int nova_capacidade;

    if(dic->capacidade == 0)
        nova_capacidade = CAPACIDADE_INICIAL;
    else
        nova_capacidade = dic->capacidade * 2;

    // Evita estouro no tamanho da alocacao
    if((size_t)nova_capacidade > SIZE_MAX / sizeof(*dic->palavras))
        return 0;

    char (*temp)[TAM_PALAVRA] = realloc(dic->palavras, nova_capacidade * sizeof(*dic->palavras));

    if(temp == NULL)
        return 0;

    dic->palavras = temp;
    dic->capacidade = nova_capacidade;
    return 1;
}

void liberar_dicionario(Dicionario *dic){
    if(dic == NULL)
        return;

    free(dic->palavras);
    dic->palavras = NULL;
    dic->quantidade = 0;
    dic->capacidade = 0;
}

// Decodifica letras acentuadas e converte maiusculas
static unsigned letra(const unsigned char **p){
    unsigned c = *(*p)++;

    if(c == 0xC3 && **p >= 0x80 && **p <= 0xBF){
        c = 0xC0 + (*(*p)++ - 0x80);

        if(c >= 0xC0 && c <= 0xDE && c != 0xD7)
            c += 32;
    }
    else if(c >= 'A' && c <= 'Z'){
        c += 32;
    }
    return c;
}

// Retorna a letra sem acento para a ordenacao alfabetica
static unsigned base(unsigned c){
    if(c >= 0xE0 && c <= 0xE5) return 'a';
    if(c == 0xE7) return 'c';
    if(c >= 0xE8 && c <= 0xEB) return 'e';
    if(c >= 0xEC && c <= 0xEF) return 'i';
    if(c >= 0xF2 && c <= 0xF6) return 'o';
    if(c >= 0xF9 && c <= 0xFC) return 'u';
    return c;
}

static int comparar_utf8(const char *a, const char *b, int primario){
    const unsigned char *x = (const unsigned char *)a;
    const unsigned char *y = (const unsigned char *)b;

    while(*x && *y){
        unsigned u = letra(&x);
        unsigned v = letra(&y);

        if(primario){
            u = base(u);
            v = base(v);
        }

        if(u < v)
            return -1;
        if(u > v)
            return 1;
    }
    return (*x != 0) - (*y != 0);
}

// Compara primeiro sem acentos e depois com acentos
static int comparar_palavras(const char *a, const char *b){
    int resultado = comparar_utf8(a, b, 1);

    if(resultado != 0)
        return resultado;

    return comparar_utf8(a, b, 0);
}

// Junta duas partes ordenadas do vetor
static void merge(Dicionario *dic, char (*aux)[TAM_PALAVRA], int inicio, int meio, int fim){
    int i = inicio;
    int j = meio + 1;
    int k = inicio;

    while(i <= meio && j <= fim){
        if(comparar_palavras(dic->palavras[i], dic->palavras[j]) <= 0){
            strcpy(aux[k], dic->palavras[i]);
            i++;
        }
        else{
            strcpy(aux[k], dic->palavras[j]);
            j++;
        }
        k++;
    }

    // Copia os elementos restantes
    while(i <= meio){
        strcpy(aux[k], dic->palavras[i]);
        i++;
        k++;
    }

    while(j <= fim){
        strcpy(aux[k], dic->palavras[j]);
        j++;
        k++;
    }

    for(i = inicio; i <= fim; i++)
        strcpy(dic->palavras[i], aux[i]);
}

// Divide o vetor em metades ate conseguir ordena-lo
static void merge_sort(Dicionario *dic, char (*aux)[TAM_PALAVRA], int inicio, int fim){
    if(inicio >= fim)
        return;

    int meio = inicio + (fim - inicio) / 2;

    merge_sort(dic, aux, inicio, meio);
    merge_sort(dic, aux, meio + 1, fim);
    merge(dic, aux, inicio, meio, fim);
}

int ordenar_dicionario(Dicionario *dic){
    if(dic == NULL)
        return 0;

    if(dic->quantidade <= 1)
        return 1;

    if((size_t)dic->quantidade > SIZE_MAX / sizeof(*dic->palavras))
        return 0;

    char (*aux)[TAM_PALAVRA] = malloc(dic->quantidade * sizeof(*aux));

    if(aux == NULL)
        return 0;

    merge_sort(dic, aux, 0, dic->quantidade - 1);
    free(aux);
    return 1;
}

// Verifica se a palavra possui um tamanho valido e nao contem espacos
static int palavra_valida(const char *p){
    if(p == NULL || *p == '\0' || strlen(p) >= TAM_PALAVRA)
        return 0;

    for(; *p; p++){
        unsigned char c = (unsigned char)*p;
        if(c <= 32 || c == 127)
            return 0;
    }
    return 1;
}

// Carrega o dicionario sem perder os dados anteriores em caso de erro
int carregar_dicionario(Dicionario *dic, const char *arquivo){
    if(dic == NULL || arquivo == NULL)
        return 0;

    FILE *f = fopen(arquivo, "r");
    if(f == NULL)
        return 0;

    Dicionario novo = {0};
    int ok = inicializar_dicionario(&novo);
    char linha[TAM_PALAVRA + 2];

    while(ok && fgets(linha, sizeof(linha), f)){
        int n = (int)strlen(linha);

        if(n > 0 && linha[n - 1] != '\n' && !feof(f)){
            ok = 0;
            break;
        }

        linha[strcspn(linha, "\r\n")] = '\0';

        if(linha[0] == '\0')
            continue;

        if(!palavra_valida(linha)){
            ok = 0;
            break;
        }

        if(novo.quantidade == novo.capacidade && !aumentar_capacidade_dicionario(&novo)){
            ok = 0;
            break;
        }

        strcpy(novo.palavras[novo.quantidade], linha);
        novo.quantidade++;
    }

    if(ferror(f))
        ok = 0;
    if(fclose(f) != 0)
        ok = 0;
    if(ok)
        ok = ordenar_dicionario(&novo);

    if(!ok){
        liberar_dicionario(&novo);
        return 0;
    }

    // Remove palavras duplicadas apos a ordenacao
    int destino = 0;

    for(int i = 0; i < novo.quantidade; i++){
        if(destino > 0 && comparar_palavras(novo.palavras[destino - 1], novo.palavras[i]) == 0)
            continue;

        if(destino != i)
            memmove(novo.palavras[destino], novo.palavras[i], strlen(novo.palavras[i]) + 1);

        destino++;
    }

    novo.quantidade = destino;
    liberar_dicionario(dic);
    *dic = novo;
    return 1;
}

// Encontra a posicao de uma palavra usando busca binaria
static int posicao_insercao(const Dicionario *dic, const char *palavra){
    int inicio = 0;
    int fim = dic->quantidade;

    while(inicio < fim){
        int meio = inicio + (fim - inicio) / 2;

        if(comparar_palavras(dic->palavras[meio], palavra) < 0)
            inicio = meio + 1;
        else
            fim = meio;
    }
    return inicio;
}

int buscar_palavra_dicionario(const Dicionario *dic, const char *palavra){
    if(dic == NULL || !palavra_valida(palavra))
        return -1;

    int i = posicao_insercao(dic, palavra);

    if(i < dic->quantidade && comparar_palavras(dic->palavras[i], palavra) == 0)
        return i;

    return -1;
}

// Insere uma palavra mantendo a ordem alfabetica
int adicionar_palavra_dicionario(Dicionario *dic, const char *palavra){
    if(dic == NULL || !palavra_valida(palavra))
        return 0;

    int i = posicao_insercao(dic, palavra);

    if(i < dic->quantidade && comparar_palavras(dic->palavras[i], palavra) == 0)
        return 0;

    char copia[TAM_PALAVRA];
    strcpy(copia, palavra);

    if(dic->quantidade == dic->capacidade && !aumentar_capacidade_dicionario(dic))
        return 0;

    for(int j = dic->quantidade; j > i; j--)
        memmove(dic->palavras[j], dic->palavras[j - 1], strlen(dic->palavras[j - 1]) + 1);

    strcpy(dic->palavras[i], copia);
    dic->quantidade++;
    return 1;
}

int remover_palavra_dicionario(Dicionario *dic, const char *palavra){
    int i = buscar_palavra_dicionario(dic, palavra);

    if(i < 0)
        return 0;

    for(int j = i; j < dic->quantidade - 1; j++)
        memmove(dic->palavras[j], dic->palavras[j + 1], strlen(dic->palavras[j + 1]) + 1);

    dic->quantidade--;
    return 1;
}

void listar_dicionario(const Dicionario *dic){
    if(dic == NULL)
        return;

    for(int i = 0; i < dic->quantidade; i++)
        puts(dic->palavras[i]);
}

// Salva em um arquivo temporario antes de substituir o original
int salvar_dicionario(const Dicionario *dic, const char *arquivo){
    if(dic == NULL || arquivo == NULL || *arquivo == '\0')
        return 0;

    size_t n = strlen(arquivo);
    if(n > SIZE_MAX - 5)
        return 0;

    char *temp = malloc(n + 5);
    if(temp == NULL)
        return 0;

    sprintf(temp, "%s.tmp", arquivo);
    FILE *f = fopen(temp, "wx");

    if(f == NULL){
        free(temp);
        return 0;
    }

    int ok = 1;

    for(int i = 0; i < dic->quantidade && ok; i++){
        if(fprintf(f, "%s\n", dic->palavras[i]) < 0)
            ok = 0;
    }

    if(fclose(f) != 0)
        ok = 0;
    if(ok && rename(temp, arquivo) != 0)
        ok = 0;
    if(!ok)
        remove(temp);

    free(temp);
    return ok;
}