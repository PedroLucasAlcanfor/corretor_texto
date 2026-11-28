#include "texto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

int carregar_texto(Texto *texto, const char *caminho){
    if(texto == NULL || caminho == NULL)
        return 0;

    FILE *arquivo = fopen(caminho, "rb");
    if(arquivo == NULL)
        return 0;

    size_t capacidade = 128;
    size_t tamanho = 0;
    char *novo_conteudo = malloc(capacidade);

    if(novo_conteudo == NULL){
        fclose(arquivo);
        return 0;
    }

    int caractere;

    // Le um byte por vez ate o fim do arquivo
    while((caractere = fgetc(arquivo)) != EOF){
        if(tamanho + 1 >= capacidade){
            if(capacidade > SIZE_MAX / 2){
                free(novo_conteudo);
                fclose(arquivo);
                return 0;
            }

            size_t nova_capacidade = capacidade * 2;
            char *temporario = realloc(novo_conteudo, nova_capacidade);

            if(temporario == NULL){
                free(novo_conteudo);
                fclose(arquivo);
                return 0;
            }

            novo_conteudo = temporario;
            capacidade = nova_capacidade;
        }

        novo_conteudo[tamanho] = (char)caractere;
        tamanho++;
    }

    if(ferror(arquivo)){
        free(novo_conteudo);
        fclose(arquivo);
        return 0;
    }

    if(fclose(arquivo) != 0){
        free(novo_conteudo);
        return 0;
    }

    novo_conteudo[tamanho] = '\0';

    // Reserva memoria para guardar uma copia do caminho
    size_t tamanho_nome = strlen(caminho) + 1;
    char *novo_nome_arquivo = malloc(tamanho_nome);

    if(novo_nome_arquivo == NULL){
        free(novo_conteudo);
        return 0;
    }

    memcpy(novo_nome_arquivo, caminho, tamanho_nome);

    // Libera os dados do texto anterior
    free(texto->nome_arquivo);
    free(texto->conteudo);

    texto->nome_arquivo = novo_nome_arquivo;
    texto->conteudo = novo_conteudo;
    texto->tamanho = tamanho;
    texto->quantidade_palavras = 0;
    return 1;
}

void visualizar_texto(const Texto *texto){
    if(texto == NULL || texto->conteudo == NULL){
        printf("Nenhum texto foi carregado.\n");
        return;
    }

    printf("\nArquivo: %s\n", texto->nome_arquivo);
    printf("\nConteudo do texto:\n");
    printf("%s\n", texto->conteudo);
    printf("\nTamanho: %zu bytes\n", texto->tamanho);
}

// Verifica se o byte pode fazer parte de uma palavra
int eh_caractere_palavra(unsigned char caractere){
    return (caractere >= 'A' && caractere <= 'Z') ||
           (caractere >= 'a' && caractere <= 'z') ||
           caractere == 0xC3 ||
           (caractere >= 0x80 && caractere <= 0xBF) ||
           caractere == '-' ||
           caractere == '\'';
}

size_t contar_palavras_texto(Texto *texto){
    if(texto == NULL)
        return 0;

    texto->quantidade_palavras = 0;
    if(texto->conteudo == NULL)
        return 0;

    int dentro_palavra = 0;

    for(size_t i = 0; i < texto->tamanho; i++){
        unsigned char caractere = (unsigned char)texto->conteudo[i];
        int eh_palavra = eh_caractere_palavra(caractere);

        if(eh_palavra){
            // Conta somente no inicio de uma palavra
            if(dentro_palavra == 0){
                texto->quantidade_palavras++;
                dentro_palavra = 1;
            }
        }
        else{
            dentro_palavra = 0;
        }
    }
    return texto->quantidade_palavras;
}

// Busca palavras inteiras e mostra suas posicoes
size_t buscar_palavra_texto(const Texto *texto, const char *palavra){
    if(texto == NULL || texto->conteudo == NULL || palavra == NULL)
        return 0;
    if(palavra[0] == '\0')
        return 0;

    size_t tamanho_palavra = strlen(palavra);
    size_t quantidade = 0;
    const char *ocorrencia = texto->conteudo;

    while((ocorrencia = strstr(ocorrencia, palavra)) != NULL){
        size_t posicao = (size_t)(ocorrencia - texto->conteudo);
        size_t fim = posicao + tamanho_palavra;

        // Verifica os caracteres antes e depois da palavra
        int inicio_valido = posicao == 0 || !eh_caractere_palavra((unsigned char)texto->conteudo[posicao - 1]);
        int fim_valido = fim == texto->tamanho || !eh_caractere_palavra((unsigned char)texto->conteudo[fim]);

        if(inicio_valido && fim_valido){
            quantidade++;
            printf("Palavra encontrada na posicao: %zu\n", posicao);
        }
        ocorrencia += tamanho_palavra;
    }

    printf("Total de ocorrencias de '%s': %zu\n", palavra, quantidade);
    return quantidade;
}

// Salva o texto sem sobrescrever arquivos existentes
int salvar_texto_corrigido(const Texto *texto, const char *caminho_saida){
    if(texto == NULL || texto->conteudo == NULL || texto->nome_arquivo == NULL || caminho_saida == NULL)
        return 0;
    if(caminho_saida[0] == '\0')
        return 0;

    if(strcmp(texto->nome_arquivo, caminho_saida) == 0){
        printf("Erro: nao e permitido sobrescrever o arquivo original.\n");
        return 0;
    }

    FILE *verificacao = fopen(caminho_saida, "rb");

    if(verificacao != NULL){
        fclose(verificacao);
        printf("Erro: o arquivo de saida ja existe.\n");
        return 0;
    }

    FILE *arquivo = fopen(caminho_saida, "wb");

    if(arquivo == NULL){
        perror("Erro ao criar arquivo");
        return 0;
    }

    size_t bytes_escritos = fwrite(texto->conteudo, 1, texto->tamanho, arquivo);

    if(bytes_escritos != texto->tamanho){
        printf("Erro durante a escrita do arquivo.\n");
        fclose(arquivo);
        remove(caminho_saida);
        return 0;
    }

    if(fclose(arquivo) != 0){
        perror("Erro ao fechar o arquivo");
        return 0;
    }
    return 1;
}

void liberar_texto(Texto *texto){
    if(texto == NULL)
        return;

    free(texto->nome_arquivo);
    free(texto->conteudo);

    texto->nome_arquivo = NULL;
    texto->conteudo = NULL;
    texto->tamanho = 0;
    texto->quantidade_palavras = 0;
}