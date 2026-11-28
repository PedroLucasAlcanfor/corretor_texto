#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>
#include "texto.h"
#include "analise.h"
#include "correcao.h"
#include "dicionario.h"

#define ARQUIVO_HISTORICO "dados/historico.txt"
#define ARQUIVO_TEMPORARIO "dados/historico.tmp"

static ListaCorrecoes historico = {0};
static int historico_carregado = 0;

// Funcoes internas
static void limpar_buffer(void);
static int carregar_historico(void);
static int salvar_historico(void);
static int registrar_correcao(const Correcao *correcao);
static void ajustar_maiusculas(const char *original, char *sugestao);
static void substituir_palavra(Texto *texto, char *original, char *nova);
static void atualizar_posicoes(ListaOcorrencias *ocorrencias, size_t posicao, size_t tamanho_original, size_t tamanho_novo);
static int escolher_modo_correcao(void);
static size_t corrigir_ocorrencias_iguais(Texto *texto, ListaOcorrencias *ocorrencias, size_t indice, char *nova);
static void ignorar_ocorrencias_iguais(ListaOcorrencias *ocorrencias, size_t indice);

int carregar_dados_iniciais(Texto *texto, Dicionario *dicionario){
    if(texto == NULL || dicionario == NULL)
        return 0;

    inicializar_historico();

    if(!historico_carregado){
        printf("\nErro ao carregar historico.\n");
        return 0;
    }

    printf("\nCarregando dicionario...\n");

    if(!carregar_dicionario(dicionario, ARQUIVO_DICIONARIO)){
        printf("\nErro ao carregar dicionario.\n");
        return 0;
    }

    printf("Dicionario carregado com sucesso!\n");
    printf("Quantidade de palavras: %d\n", dicionario->quantidade);
    return 1;
}

void exibir_menu(void){
    printf("\nCorretor de texto\n");
    printf("1  - Carregar arquivo de texto\n");
    printf("2  - Visualizar texto\n");
    printf("3  - Verificar ortografia\n");
    printf("4  - Consultar sugestoes de correcao\n");
    printf("5  - Corrigir palavras\n");
    printf("6  - Buscar palavra no texto\n");
    printf("7  - Consultar dicionario\n");
    printf("8  - Adicionar palavra ao dicionario\n");
    printf("9  - Remover palavra do dicionario\n");
    printf("10 - Salvar texto corrigido\n");
    printf("11 - Consultar historico\n");
    printf("12 - Sair do sistema\n");
    printf("Escolha uma opcao: ");
}

static void limpar_buffer(void){
    int caractere;
    while((caractere = getchar()) != '\n' && caractere != EOF);
}

// Le uma opcao e verifica se a entrada e um numero inteiro valido
int ler_opcao(void){
    char entrada[64];
    char *fim;

    if(fgets(entrada, sizeof(entrada), stdin) == NULL)
        return -1;

    if(strchr(entrada, '\n') == NULL && !feof(stdin)){
        limpar_buffer();
        return -1;
    }

    errno = 0;
    long opcao = strtol(entrada, &fim, 10);

    if(fim == entrada || errno == ERANGE || opcao < INT_MIN || opcao > INT_MAX)
        return -1;

    while(isspace((unsigned char)*fim))
        fim++;

    if(*fim != '\0')
        return -1;

    return (int)opcao;
}

// Le uma linha sem ultrapassar o tamanho do vetor
int ler_linha(char *entrada, size_t tamanho){
    if(entrada == NULL || tamanho == 0)
        return 0;

    size_t i = 0;
    int c, invalida = 0;

    while((c = getchar()) != EOF && c != '\n'){
        if(c == '\0' || c == '\r' || i == tamanho - 1)
            invalida = 1;
        else
            entrada[i++] = (char)c;
    }

    entrada[i] = '\0';

    if(invalida){
        entrada[0] = '\0';
        printf("\nEntrada muito longa ou invalida.\n");
        return 0;
    }
    return i > 0 && !ferror(stdin);
}

int ler_palavra(char *palavra, size_t tamanho){
    if(!ler_linha(palavra, tamanho))
        return 0;

    for(size_t i = 0; palavra[i] != '\0'; i++){
        if(!eh_caractere_palavra((unsigned char)palavra[i])){
            printf("\nPalavra invalida.\n");
            return 0;
        }
    }
    return 1;
}

void menu_correcoes(Texto *texto, Dicionario *dicionario, ListaOcorrencias *ocorrencias, ListaCorrecoes *correcoes){
    if(texto == NULL || texto->conteudo == NULL){
        printf("\nNenhum texto carregado.\n");
        return;
    }

    int opcao;

    do{
        printf("\nCorrigir palavras\n");
        printf("1 - Corrigir erros ortograficos com sugestoes\n");
        printf("2 - Corrigir palavra manualmente\n");
        printf("3 - Corrigir texto automaticamente\n");
        printf("4 - Corrigir palavra especifica com sugestoes\n");
        printf("0 - Voltar ao menu principal\n");
        printf("Escolha uma opcao: ");

        opcao = ler_opcao();

        if(feof(stdin) || ferror(stdin))
            return;

        switch(opcao){
            case 1:
                // Atualiza as posicoes das palavras antes da correcao
                if(ocorrencias == NULL || !verificar_ortografia(texto, dicionario, ocorrencias)){
                    printf("\nErro ao verificar ortografia.\n");
                    break;
                }
                processar_correcoes(texto, dicionario, ocorrencias, correcoes);
                break;

            case 2:
                corrigir_manualmente(texto);
                liberar_ocorrencias(ocorrencias);
                break;

            case 3:
                corrigir_automaticamente(texto, dicionario, ocorrencias);
                break;

            case 4:
                corrigir_palavra_com_sugestoes(texto, dicionario);
                liberar_ocorrencias(ocorrencias);
                break;

            case 0:
                break;

            default:
                printf("\nOpcao invalida.\n");
                break;
        }
    }while(opcao != 0);
}

// Escolhe entre correcao individual e em massa
static int escolher_modo_correcao(void){
    int opcao;

    do{
        printf("\n1 - Corrigir somente esta ocorrencia\n");
        printf("2 - Corrigir todas as ocorrencias restantes desta palavra\n");
        printf("3 - Ignorar esta ocorrencia\n");
        printf("4 - Ignorar todas as ocorrencias restantes desta palavra\n");
        printf("0 - Interromper\n");
        printf("Escolha uma opcao: ");

        opcao = ler_opcao();

        if(feof(stdin) || ferror(stdin))
            return 0;

        if(opcao < 0 || opcao > 4)
            printf("\nOpcao invalida.\n");

    }while(opcao < 0 || opcao > 4);

    return opcao;
}

void corrigir_manualmente(Texto *texto){
    char original[TAM_PALAVRA];
    char nova[TAM_PALAVRA];

    if(texto == NULL || texto->conteudo == NULL){
        printf("\nNenhum texto carregado.\n");
        return;
    }

    printf("\nDigite a palavra que deseja corrigir: ");
    if(!ler_palavra(original, sizeof(original)))
        return;

    printf("Digite a palavra correta: ");
    if(!ler_palavra(nova, sizeof(nova)))
        return;

    substituir_palavra(texto, original, nova);
}

// Substitui uma palavra de acordo com a escolha do usuario
static void substituir_palavra(Texto *texto, char *original, char *nova){
    size_t inicio = 0;
    size_t encontradas = 0, corrigidas = 0, ignoradas = 0, falhas = 0;
    int modo = 0;

    if(strcmp(original, nova) == 0){
        printf("\nAs palavras sao iguais.\n");
        return;
    }

    size_t tamanho_original = strlen(original);
    size_t tamanho_novo = strlen(nova);

    while(inicio < texto->tamanho){
        char *encontrada = strstr(texto->conteudo + inicio, original);

        if(encontrada == NULL)
            break;

        size_t posicao = encontrada - texto->conteudo;

        // Verifica se encontrou uma palavra inteira
        if(posicao > 0 && eh_caractere_palavra((unsigned char)texto->conteudo[posicao - 1])){
            inicio = posicao + 1;
            continue;
        }

        if(eh_caractere_palavra((unsigned char)texto->conteudo[posicao + tamanho_original])){
            inicio = posicao + 1;
            continue;
        }

        encontradas++;

        if(modo != 2 && modo != 4){
            printf("\nOcorrencia %zu\n", encontradas);
            printf("Palavra original: %s\n", original);
            printf("Palavra nova: %s\n", nova);
            printf("Posicao: %zu\n", posicao);
            modo = escolher_modo_correcao();
        }

        if(modo == 0)
            break;

        if(modo == 3 || modo == 4){
            ignoradas++;
            inicio = posicao + tamanho_original;
            continue;
        }

        Correcao correcao = {0};
        correcao.palavra_original = original;
        correcao.palavra_nova = nova;
        correcao.posicao = posicao;

        if(aplicar_correcao(texto, &correcao)){
            corrigidas++;
            inicio = posicao + tamanho_novo;
            printf("\nCorrecao realizada: %s -> %s\n", original, nova);
        }
        else{
            falhas++;
            inicio = posicao + tamanho_original;
            printf("\nErro ao aplicar correcao.\n");
        }
    }

    if(encontradas == 0){
        printf("\nPalavra nao encontrada no texto.\n");
    }
    else{
        printf("\nResultado\n");
        printf("Ocorrencias encontradas: %zu\n", encontradas);
        printf("Palavras corrigidas: %zu\n", corrigidas);
        printf("Palavras ignoradas: %zu\n", ignoradas);
        printf("Falhas de correcao: %zu\n", falhas);
    }
}

// Permite corrigir uma palavra mesmo que ela exista no dicionario
void corrigir_palavra_com_sugestoes(Texto *texto, Dicionario *dicionario){
    Ocorrencia oc = {0};

    if(texto == NULL || texto->conteudo == NULL){
        printf("\nNenhum texto carregado.\n");
        return;
    }

    if(dicionario == NULL || dicionario->palavras == NULL || dicionario->quantidade == 0){
        printf("\nDicionario vazio ou nao carregado.\n");
        return;
    }

    printf("\nDigite a palavra que deseja corrigir: ");
    if(!ler_palavra(oc.palavra, sizeof(oc.palavra)))
        return;

    if(buscar_palavra_texto(texto, oc.palavra) == 0)
        return;

    gerar_sugestoes(&oc, dicionario);

    if(oc.quantidade_sugestoes == 0){
        printf("\nNenhuma sugestao disponivel.\n");
        return;
    }

    int quantidade = (int)oc.quantidade_sugestoes;

    for(int i = 0; i < quantidade; i++)
        ajustar_maiusculas(oc.palavra, oc.sugestoes[i]);

    exibir_sugestoes(&oc);

    int opcao;

    do{
        printf("\n0 - Cancelar\n");
        printf("Escolha uma sugestao: ");
        opcao = ler_opcao();

        if(feof(stdin) || ferror(stdin) || opcao == 0)
            return;

        if(opcao < 1 || opcao > quantidade)
            printf("\nOpcao invalida.\n");

    }while(opcao < 1 || opcao > quantidade);

    substituir_palavra(texto, oc.palavra, oc.sugestoes[opcao - 1]);
}

// Identifica maiusculas e minusculas, incluindo letras acentuadas
static int tipo_letra(const unsigned char *p, int *bytes){
    *bytes = 1;

    if(*p >= 'A' && *p <= 'Z')
        return 1;
    if(*p >= 'a' && *p <= 'z')
        return 2;

    if(*p == 0xC3 && p[1] >= 0x80 && p[1] <= 0xBF){
        *bytes = 2;

        if(p[1] <= 0x9E && p[1] != 0x97)
            return 1;
        if(p[1] >= 0xA0 && p[1] <= 0xBE && p[1] != 0xB7)
            return 2;
    }
    return 0;
}

// Preserva a inicial maiuscula ou a palavra inteira em maiusculas
static void ajustar_maiusculas(const char *original, char *sugestao){
    int primeira = 0, minusculas = 0, maiusculas = 0;
    int bytes;

    for(const unsigned char *p = (const unsigned char *)original; *p; p += bytes){
        int tipo = tipo_letra(p, &bytes);

        if(tipo && !primeira)
            primeira = tipo;
        if(tipo == 1)
            maiusculas++;
        if(tipo == 2)
            minusculas++;
    }

    if(primeira != 1)
        return;

    int todas = maiusculas > 0 && minusculas == 0;

    for(unsigned char *p = (unsigned char *)sugestao; *p; p += bytes){
        int tipo = tipo_letra(p, &bytes);

        if(!tipo)
            continue;

        if(tipo == 2){
            if(bytes == 1)
                *p -= 32;
            else
                p[1] -= 32;
        }

        if(!todas)
            break;
    }
}

// Ajusta as posicoes quando uma palavra muda de tamanho
static void atualizar_posicoes(ListaOcorrencias *ocorrencias, size_t posicao, size_t tamanho_original, size_t tamanho_novo){
    for(size_t j = 0; j < ocorrencias->quantidade; j++){
        if(ocorrencias->itens[j].posicao > posicao){
            if(tamanho_novo >= tamanho_original)
                ocorrencias->itens[j].posicao += tamanho_novo - tamanho_original;
            else
                ocorrencias->itens[j].posicao -= tamanho_original - tamanho_novo;
        }
    }
}

// Corrige todas as ocorrencias pendentes da mesma palavra
static size_t corrigir_ocorrencias_iguais(Texto *texto, ListaOcorrencias *ocorrencias, size_t indice, char *nova){
    size_t corrigidas = 0;
    char original[TAM_PALAVRA];
    strcpy(original, ocorrencias->itens[indice].palavra);

    size_t tamanho_original = strlen(original);
    size_t tamanho_novo = strlen(nova);

    for(size_t j = indice; j < ocorrencias->quantidade; j++){
        Ocorrencia *atual = &ocorrencias->itens[j];

        if(atual->status != PENDENTE)
            continue;
        if(strcmp(atual->palavra, original) != 0)
            continue;

        Correcao correcao = {0};
        correcao.palavra_original = atual->palavra;
        correcao.palavra_nova = nova;
        correcao.posicao = atual->posicao;

        if(aplicar_correcao(texto, &correcao)){
            atual->status = CORRIGIDA;
            corrigidas++;
            atualizar_posicoes(ocorrencias, atual->posicao, tamanho_original, tamanho_novo);
        }
        else{
            printf("\nErro ao corrigir %s na posicao %zu.\n", atual->palavra, atual->posicao);
        }
    }
    return corrigidas;
}

static void ignorar_ocorrencias_iguais(ListaOcorrencias *ocorrencias, size_t indice){
    char *original = ocorrencias->itens[indice].palavra;
    size_t ignoradas = 0;

    for(size_t j = indice; j < ocorrencias->quantidade; j++){
        Ocorrencia *atual = &ocorrencias->itens[j];

        if(atual->status == PENDENTE && strcmp(atual->palavra, original) == 0){
            atual->status = IGNORADA;
            ignoradas++;
        }
    }
    printf("\nOcorrencias ignoradas: %zu\n", ignoradas);
}

// Corrige os erros ortograficos usando a primeira sugestao
void corrigir_automaticamente(Texto *texto, Dicionario *dicionario, ListaOcorrencias *ocorrencias){
    size_t corrigidas = 0, sem_sugestoes = 0, falhas = 0;

    if(texto == NULL || texto->conteudo == NULL){
        printf("\nNenhum texto carregado.\n");
        return;
    }

    if(dicionario == NULL || dicionario->palavras == NULL || dicionario->quantidade == 0){
        printf("\nDicionario vazio ou nao carregado.\n");
        return;
    }

    if(ocorrencias == NULL || !verificar_ortografia(texto, dicionario, ocorrencias)){
        printf("\nErro ao verificar ortografia.\n");
        return;
    }

    if(ocorrencias->quantidade == 0){
        printf("\nNenhuma ocorrencia encontrada.\n");
        return;
    }

    printf("\nCorrecao automatica\n");
    printf("Ocorrencias encontradas: %zu\n", ocorrencias->quantidade);
    printf("Cada palavra sera substituida pela primeira sugestao.\n");
    printf("1 - Confirmar correcao automatica\n");
    printf("0 - Cancelar\n");
    printf("Escolha uma opcao: ");

    if(ler_opcao() != 1){
        printf("\nCorrecao automatica cancelada.\n");
        return;
    }

    for(size_t i = 0; i < ocorrencias->quantidade; i++){
        Ocorrencia *atual = &ocorrencias->itens[i];
        gerar_sugestoes(atual, dicionario);

        if(atual->quantidade_sugestoes == 0){
            atual->status = IGNORADA;
            sem_sugestoes++;
            continue;
        }

        char *palavra_nova = atual->sugestoes[0];
        ajustar_maiusculas(atual->palavra, palavra_nova);

        size_t tamanho_original = strlen(atual->palavra);
        size_t tamanho_novo = strlen(palavra_nova);

        Correcao correcao = {0};
        correcao.palavra_original = atual->palavra;
        correcao.palavra_nova = palavra_nova;
        correcao.posicao = atual->posicao;

        if(aplicar_correcao(texto, &correcao)){
            atual->status = CORRIGIDA;
            corrigidas++;
            atualizar_posicoes(ocorrencias, atual->posicao, tamanho_original, tamanho_novo);
            printf("%zu - %s -> %s\n", i + 1, atual->palavra, palavra_nova);
        }
        else{
            falhas++;
            printf("Erro ao corrigir: %s\n", atual->palavra);
        }
    }

    printf("\nResultado da correcao automatica\n");
    printf("Ocorrencias encontradas: %zu\n", ocorrencias->quantidade);
    printf("Palavras corrigidas: %zu\n", corrigidas);
    printf("Palavras sem sugestoes: %zu\n", sem_sugestoes);
    printf("Falhas de correcao: %zu\n", falhas);

    liberar_ocorrencias(ocorrencias);
}

// Apresenta sugestoes para cada erro encontrado no texto
void processar_correcoes(Texto *texto, Dicionario *dicionario, ListaOcorrencias *ocorrencias, ListaCorrecoes *correcoes){
    (void)correcoes;

    if(texto == NULL || texto->conteudo == NULL){
        printf("\nNenhum texto carregado.\n");
        return;
    }

    if(dicionario == NULL || dicionario->palavras == NULL){
        printf("\nDicionario nao carregado.\n");
        return;
    }

    if(ocorrencias == NULL || ocorrencias->quantidade == 0){
        printf("\nNenhuma ocorrencia encontrada.\n");
        return;
    }

    for(size_t i = 0; i < ocorrencias->quantidade; i++){
        Ocorrencia *atual = &ocorrencias->itens[i];

        if(atual->status != PENDENTE)
            continue;

        // Verifica se a palavra foi adicionada ao dicionario anteriormente
        if(buscar_palavra_dicionario(dicionario, atual->palavra) >= 0){
            atual->status = ADICIONADA_DICIONARIO;
            continue;
        }

        int opcao, finalizada = 0;
        gerar_sugestoes(atual, dicionario);

        int quantidade = MAX_SUGESTOES;
        if(atual->quantidade_sugestoes < MAX_SUGESTOES)
            quantidade = (int)atual->quantidade_sugestoes;

        for(int j = 0; j < quantidade; j++)
            ajustar_maiusculas(atual->palavra, atual->sugestoes[j]);

        while(!finalizada){
            char manual[TAM_PALAVRA];
            char *palavra_nova = NULL;

            printf("\nCorrecao de palavra\n");
            printf("Palavra incorreta: %s\n", atual->palavra);
            printf("Posicao: %zu\n", atual->posicao);
            printf("\nSugestoes:\n");

            if(quantidade == 0)
                printf("Nenhuma sugestao disponivel.\n");

            for(int j = 0; j < quantidade; j++)
                printf("%d - %s (distancia: %d)\n", j + 1, atual->sugestoes[j], atual->distancias[j]);

            printf("\n6 - Digitar correcao manualmente\n");
            printf("7 - Ignorar palavra\n");
            printf("8 - Adicionar palavra ao dicionario\n");
            printf("9 - Ignorar todas as ocorrencias restantes desta palavra\n");
            printf("0 - Interromper correcoes\n");
            printf("Escolha uma opcao: ");

            opcao = ler_opcao();

            if(feof(stdin) || ferror(stdin))
                return;

            if(opcao == 0){
                printf("\nProcessamento interrompido.\n");
                return;
            }

            if(opcao == 7){
                atual->status = IGNORADA;
                printf("\nPalavra ignorada.\n");
                finalizada = 1;
                continue;
            }

            if(opcao == 9){
                ignorar_ocorrencias_iguais(ocorrencias, i);
                finalizada = 1;
                continue;
            }

            if(opcao == 8){
                if(adicionar_erro_ao_dicionario(dicionario, atual->palavra)){
                    atual->status = ADICIONADA_DICIONARIO;
                    printf("\nPalavra adicionada ao dicionario com sucesso!\n");
                    finalizada = 1;
                }
                else{
                    printf("\nErro ao adicionar palavra ao dicionario.\n");
                }
                continue;
            }

            if(opcao == 6){
                printf("\nDigite a palavra correta: ");

                if(!ler_palavra(manual, sizeof(manual)))
                    continue;

                palavra_nova = manual;
            }
            else if(opcao >= 1 && opcao <= quantidade){
                palavra_nova = atual->sugestoes[opcao - 1];
            }
            else{
                printf("\nOpcao invalida.\n");
                continue;
            }

            if(palavra_nova == NULL)
                continue;

            if(strcmp(atual->palavra, palavra_nova) == 0){
                printf("\nAs palavras sao iguais.\n");
                continue;
            }

            printf("\nPalavra original: %s\n", atual->palavra);
            printf("Palavra nova: %s\n", palavra_nova);

            int modo = escolher_modo_correcao();

            if(modo == 0)
                return;

            if(modo == 3){
                atual->status = IGNORADA;
                finalizada = 1;
                continue;
            }

            if(modo == 4){
                ignorar_ocorrencias_iguais(ocorrencias, i);
                finalizada = 1;
                continue;
            }

            if(modo == 2){
                size_t total = corrigir_ocorrencias_iguais(texto, ocorrencias, i, palavra_nova);
                printf("\nTotal de palavras corrigidas: %zu\n", total);

                if(atual->status == CORRIGIDA)
                    finalizada = 1;

                continue;
            }

            size_t tamanho_original = strlen(atual->palavra);
            size_t tamanho_novo = strlen(palavra_nova);

            Correcao correcao = {0};
            correcao.palavra_original = atual->palavra;
            correcao.palavra_nova = palavra_nova;
            correcao.posicao = atual->posicao;

            if(aplicar_correcao(texto, &correcao)){
                atual->status = CORRIGIDA;
                atualizar_posicoes(ocorrencias, atual->posicao, tamanho_original, tamanho_novo);
                printf("\nCorrecao realizada com sucesso!\n");
                finalizada = 1;
            }
            else{
                printf("\nErro ao aplicar correcao.\n");
            }
        }
    }
    printf("\nProcessamento de correcoes finalizado.\n");
}

// Substitui uma palavra e registra a alteracao no historico
int aplicar_correcao(Texto *texto, const Correcao *correcao){
    if(texto == NULL || correcao == NULL || texto->conteudo == NULL ||
       correcao->palavra_original == NULL || correcao->palavra_nova == NULL)
        return 0;

    size_t tamanho_original = strlen(correcao->palavra_original);
    size_t tamanho_novo = strlen(correcao->palavra_nova);
    size_t posicao = correcao->posicao;

    if(tamanho_original == 0 || tamanho_novo == 0)
        return 0;

    if(posicao > texto->tamanho || tamanho_original > texto->tamanho - posicao)
        return 0;

    if(strncmp(texto->conteudo + posicao, correcao->palavra_original, tamanho_original) != 0)
        return 0;

    if(tamanho_novo > SIZE_MAX - 1 - (texto->tamanho - tamanho_original))
        return 0;

    size_t novo_tamanho = texto->tamanho - tamanho_original + tamanho_novo;
    char *novo_conteudo = malloc(novo_tamanho + 1);

    if(novo_conteudo == NULL)
        return 0;

    // Copia o trecho anterior, a nova palavra e o trecho posterior
    memcpy(novo_conteudo, texto->conteudo, posicao);
    memcpy(novo_conteudo + posicao, correcao->palavra_nova, tamanho_novo);
    memcpy(novo_conteudo + posicao + tamanho_novo, texto->conteudo + posicao + tamanho_original, texto->tamanho - posicao - tamanho_original);

    novo_conteudo[novo_tamanho] = '\0';

    Correcao registro = {0};
    registro.palavra_original = correcao->palavra_original;
    registro.palavra_nova = correcao->palavra_nova;
    registro.posicao = correcao->posicao;

    if(texto->nome_arquivo != NULL)
        registro.nome_arquivo = texto->nome_arquivo;
    else
        registro.nome_arquivo = "Nao informado";

    inicializar_historico();

    if(!historico_carregado || !registrar_correcao(&registro)){
        free(novo_conteudo);
        return 0;
    }

    free(texto->conteudo);
    texto->conteudo = novo_conteudo;
    texto->tamanho = novo_tamanho;
    contar_palavras_texto(texto);

    if(!salvar_historico())
        printf("\nAviso: historico nao foi salvo.\n");

    return 1;
}

// Adiciona uma palavra ao dicionario e salva a alteracao
int adicionar_erro_ao_dicionario(Dicionario *dicionario, const char *palavra){
    if(dicionario == NULL || dicionario->palavras == NULL || palavra == NULL)
        return 0;

    if(palavra[0] == '\0' || strlen(palavra) >= TAM_PALAVRA)
        return 0;

    if(buscar_palavra_dicionario(dicionario, palavra) >= 0)
        return 0;

    char nova[TAM_PALAVRA];
    strcpy(nova, palavra);
    converter_para_minuscula(nova);

    if(!adicionar_palavra_dicionario(dicionario, nova))
        return 0;

    if(!salvar_dicionario(dicionario, ARQUIVO_DICIONARIO)){
        remover_palavra_dicionario(dicionario, nova);
        printf("\nErro ao salvar dicionario.\n");
        return 0;
    }
    return 1;
}

// Recupera as correcoes realizadas anteriormente
static int carregar_historico(void){
    FILE *arquivo = fopen(ARQUIVO_HISTORICO, "r");
    char linha[1024];

    if(arquivo == NULL)
        return errno == ENOENT;

    while(fgets(linha, sizeof(linha), arquivo) != NULL){
        Correcao correcao = {0};

        if(strchr(linha, '\n') == NULL && !feof(arquivo)){
            fclose(arquivo);
            liberar_historico();
            return 0;
        }

        linha[strcspn(linha, "\r\n")] = '\0';

        // Separa os campos do registro pelo ponto e virgula
        char *original = linha;
        char *nova = strchr(original, ';');
        char *posicao = NULL;

        if(nova != NULL)
            posicao = strchr(nova + 1, ';');

        if(nova == NULL || posicao == NULL){
            fclose(arquivo);
            liberar_historico();
            return 0;
        }

        *nova = '\0';
        nova++;
        *posicao = '\0';
        posicao++;

        char *nome = strchr(posicao, ';');

        if(nome != NULL){
            *nome = '\0';
            nome++;
        }

        char *fim;
        errno = 0;
        uintmax_t valor = strtoumax(posicao, &fim, 10);

        // Verifica se os campos do registro sao validos
        if(*original == '\0' || *nova == '\0' ||
           *posicao < '0' || *posicao > '9' || *fim != '\0' ||
           errno == ERANGE || valor > SIZE_MAX ||
           (nome != NULL && *nome == '\0')){
            fclose(arquivo);
            liberar_historico();
            return 0;
        }

        correcao.palavra_original = original;
        correcao.palavra_nova = nova;
        correcao.posicao = (size_t)valor;

        if(nome != NULL)
            correcao.nome_arquivo = nome;
        else
            correcao.nome_arquivo = "Nao informado";

        if(!registrar_correcao(&correcao)){
            fclose(arquivo);
            liberar_historico();
            return 0;
        }
    }

    if(ferror(arquivo)){
        fclose(arquivo);
        liberar_historico();
        return 0;
    }

    fclose(arquivo);
    return 1;
}

// Adiciona uma correcao ao historico na memoria
static int registrar_correcao(const Correcao *correcao){
    if(correcao == NULL || correcao->palavra_original == NULL ||
       correcao->palavra_nova == NULL || correcao->nome_arquivo == NULL)
        return 0;

    if(strpbrk(correcao->palavra_original, ";\r\n") ||
       strpbrk(correcao->palavra_nova, ";\r\n") ||
       strpbrk(correcao->nome_arquivo, "\r\n"))
        return 0;

    if(strlen(correcao->palavra_original) >= TAM_PALAVRA ||
       strlen(correcao->palavra_nova) >= TAM_PALAVRA ||
       strlen(correcao->nome_arquivo) >= 512)
        return 0;

    char *original = malloc(strlen(correcao->palavra_original) + 1);
    char *nova = malloc(strlen(correcao->palavra_nova) + 1);
    char *nome = malloc(strlen(correcao->nome_arquivo) + 1);

    if(original == NULL || nova == NULL || nome == NULL){
        free(original);
        free(nova);
        free(nome);
        return 0;
    }

    strcpy(original, correcao->palavra_original);
    strcpy(nova, correcao->palavra_nova);
    strcpy(nome, correcao->nome_arquivo);

    if(historico.quantidade == historico.capacidade){
        if(historico.capacidade > SIZE_MAX / 2){
            free(original);
            free(nova);
            free(nome);
            return 0;
        }

        size_t nova_capacidade;

        if(historico.capacidade == 0)
            nova_capacidade = 4;
        else
            nova_capacidade = historico.capacidade * 2;

        if(nova_capacidade > SIZE_MAX / sizeof(Correcao)){
            free(original);
            free(nova);
            free(nome);
            return 0;
        }

        Correcao *novo_vetor = realloc(historico.itens, nova_capacidade * sizeof(Correcao));

        if(novo_vetor == NULL){
            free(original);
            free(nova);
            free(nome);
            return 0;
        }

        historico.itens = novo_vetor;
        historico.capacidade = nova_capacidade;
    }

    Correcao *item = &historico.itens[historico.quantidade];
    item->palavra_original = original;
    item->palavra_nova = nova;
    item->posicao = correcao->posicao;
    item->nome_arquivo = nome;

    historico.quantidade++;
    return 1;
}

// Salva o historico sem perder o arquivo anterior em caso de erro
static int salvar_historico(void){
    FILE *arquivo = fopen(ARQUIVO_TEMPORARIO, "w");

    if(arquivo == NULL)
        return 0;

    for(size_t i = 0; i < historico.quantidade; i++){
        Correcao *item = &historico.itens[i];

        if(fprintf(arquivo, "%s;%s;%zu;%s\n", item->palavra_original, item->palavra_nova, item->posicao, item->nome_arquivo) < 0){
            fclose(arquivo);
            remove(ARQUIVO_TEMPORARIO);
            return 0;
        }
    }

    if(fclose(arquivo) != 0){
        remove(ARQUIVO_TEMPORARIO);
        return 0;
    }

    if(rename(ARQUIVO_TEMPORARIO, ARQUIVO_HISTORICO) != 0){
        remove(ARQUIVO_TEMPORARIO);
        return 0;
    }
    return 1;
}

void inicializar_historico(void){
    if(historico_carregado)
        return;

    historico_carregado = carregar_historico();
}

void listar_historico(void){
    inicializar_historico();

    if(!historico_carregado){
        printf("\nErro ao carregar historico.\n");
        return;
    }

    if(historico.quantidade == 0){
        printf("\nNenhuma correcao registrada.\n");
        return;
    }

    printf("\nHistorico de correcoes\n");
    printf("Total de correcoes: %zu\n", historico.quantidade);

    for(size_t i = 0; i < historico.quantidade; i++){
        Correcao *item = &historico.itens[i];

        printf("\nRegistro: %zu\n", i + 1);
        printf("Arquivo: %s\n", item->nome_arquivo);
        printf("Correcao: %s -> %s\n", item->palavra_original, item->palavra_nova);
        printf("Posicao: %zu\n", item->posicao);
    }
}

void liberar_historico(void){
    for(size_t i = 0; i < historico.quantidade; i++){
        free(historico.itens[i].palavra_original);
        free(historico.itens[i].palavra_nova);
        free(historico.itens[i].nome_arquivo);
    }

    free(historico.itens);
    historico.itens = NULL;
    historico.quantidade = 0;
    historico.capacidade = 0;
    historico_carregado = 0;
}

void liberar_memoria_geral(Texto *texto, Dicionario *dicionario, ListaOcorrencias *ocorrencias, ListaCorrecoes *correcoes){
    liberar_texto(texto);
    liberar_dicionario(dicionario);
    liberar_ocorrencias(ocorrencias);
    liberar_historico();

    if(correcoes != NULL){
        for(size_t i = 0; i < correcoes->quantidade; i++){
            free(correcoes->itens[i].palavra_original);
            free(correcoes->itens[i].palavra_nova);
            free(correcoes->itens[i].nome_arquivo);
        }

        free(correcoes->itens);
        correcoes->itens = NULL;
        correcoes->quantidade = 0;
        correcoes->capacidade = 0;
    }
}