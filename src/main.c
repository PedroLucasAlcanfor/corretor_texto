#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "correcao.h"
#include "texto.h"
#include "analise.h"
#include "dicionario.h"

int main(void){
    int opcao;
    Texto texto = {0};
    Dicionario dicionario = {0};
    ListaOcorrencias ocorrencias = {0};
    ListaCorrecoes correcoes = {0};
    char caminho[512];
    char palavra[TAM_PALAVRA];

    // Carrega o dicionario e o historico
    if(!carregar_dados_iniciais(&texto, &dicionario)){
        liberar_memoria_geral(&texto, &dicionario, &ocorrencias, &correcoes);
        return EXIT_FAILURE;
    }

    do{
        exibir_menu();
        opcao = ler_opcao();

        if(feof(stdin))
            break;

        switch(opcao){
            case 1:
                printf("\nDigite o caminho do arquivo: ");
                if(!ler_linha(caminho, sizeof(caminho)))
                    break;

                if(carregar_texto(&texto, caminho)){
                    liberar_ocorrencias(&ocorrencias);
                    contar_palavras_texto(&texto);
                    printf("\nTexto carregado com sucesso!\n");
                    printf("Quantidade de palavras: %zu\n", texto.quantidade_palavras);
                }
                else{
                    printf("\nErro ao carregar o texto.\n");
                }
                break;

            case 2:
                if(texto.conteudo == NULL){
                    printf("\nNenhum texto carregado.\n");
                    break;
                }
                visualizar_texto(&texto);
                break;

            case 3:
                if(texto.conteudo == NULL){
                    printf("\nNenhum texto carregado.\n");
                    break;
                }

                if(verificar_ortografia(&texto, &dicionario, &ocorrencias)){
                    listar_ocorrencias(&ocorrencias);
                }
                else{
                    printf("\nErro ao verificar ortografia.\n");
                }
                break;

            case 4:{
                if(texto.conteudo == NULL){
                    printf("\nNenhum texto carregado.\n");
                    break;
                }

                if(dicionario.palavras == NULL || dicionario.quantidade == 0){
                    printf("\nDicionario vazio ou nao carregado.\n");
                    break;
                }

                // Atualiza as ocorrencias antes de gerar sugestoes
                if(!verificar_ortografia(&texto, &dicionario, &ocorrencias)){
                    printf("\nErro ao verificar ortografia.\n");
                    break;
                }

                if(ocorrencias.quantidade == 0){
                    printf("\nNenhuma ocorrencia encontrada.\n");
                    break;
                }

                listar_ocorrencias(&ocorrencias);
                printf("\nEscolha o numero da ocorrencia: ");
                int escolha = ler_opcao();

                if(escolha < 1 || (size_t)escolha > ocorrencias.quantidade){
                    printf("\nOcorrencia invalida.\n");
                    break;
                }

                gerar_sugestoes(&ocorrencias.itens[escolha - 1], &dicionario);
                exibir_sugestoes(&ocorrencias.itens[escolha - 1]);
                break;
            }

            case 5:
                menu_correcoes(&texto, &dicionario, &ocorrencias, &correcoes);
                break;

            case 6:
                if(texto.conteudo == NULL){
                    printf("\nNenhum texto carregado.\n");
                    break;
                }

                printf("\nDigite a palavra que deseja buscar: ");
                if(!ler_palavra(palavra, sizeof(palavra)))
                    break;

                buscar_palavra_texto(&texto, palavra);
                break;

            case 7:{
                int escolha;

                do{
                    printf("\nConsultar dicionario\n");
                    printf("1 - Buscar palavra\n");
                    printf("2 - Listar todas as palavras\n");
                    printf("3 - Consultar quantidade de palavras\n");
                    printf("0 - Voltar\n");
                    printf("Escolha uma opcao: ");

                    escolha = ler_opcao();
                    if(feof(stdin))
                        break;

                    switch(escolha){
                        case 1:{
                            printf("\nDigite a palavra: ");
                            if(!ler_palavra(palavra, sizeof(palavra)))
                                break;

                            int posicao = buscar_palavra_dicionario(&dicionario, palavra);

                            if(posicao >= 0){
                                printf("\nPalavra encontrada: %s\n", dicionario.palavras[posicao]);
                                printf("Indice no dicionario: %d\n", posicao);
                            }
                            else{
                                printf("\nPalavra nao encontrada no dicionario.\n");
                            }
                            break;
                        }

                        case 2:
                            listar_dicionario(&dicionario);
                            break;

                        case 3:
                            printf("\nQuantidade de palavras: %d\n", dicionario.quantidade);
                            break;

                        case 0:
                            break;

                        default:
                            printf("\nOpcao invalida.\n");
                            break;
                    }
                }while(escolha != 0 && !feof(stdin));
                break;
            }

            case 8:
                printf("\nDigite a palavra que deseja adicionar: ");
                if(!ler_palavra(palavra, sizeof(palavra)))
                    break;

                if(buscar_palavra_dicionario(&dicionario, palavra) >= 0){
                    printf("\nA palavra ja existe no dicionario.\n");
                    break;
                }

                if(adicionar_erro_ao_dicionario(&dicionario, palavra)){
                    liberar_ocorrencias(&ocorrencias);
                    printf("\nPalavra adicionada com sucesso!\n");
                }
                else{
                    printf("\nErro ao adicionar palavra.\n");
                }
                break;

            case 9:{
                printf("\nDigite a palavra que deseja remover: ");
                if(!ler_palavra(palavra, sizeof(palavra)))
                    break;

                int posicao = buscar_palavra_dicionario(&dicionario, palavra);

                if(posicao < 0){
                    printf("\nPalavra nao encontrada no dicionario.\n");
                    break;
                }

                // Guarda a palavra para restaurar em caso de erro
                char original[TAM_PALAVRA];
                strcpy(original, dicionario.palavras[posicao]);

                if(!remover_palavra_dicionario(&dicionario, original)){
                    printf("\nErro ao remover palavra.\n");
                    break;
                }

                if(!salvar_dicionario(&dicionario, ARQUIVO_DICIONARIO)){
                    if(!adicionar_palavra_dicionario(&dicionario, original)){
                        printf("\nErro critico ao restaurar palavra.\n");
                        liberar_ocorrencias(&ocorrencias);
                    }
                    printf("\nErro ao salvar dicionario.\n");
                    break;
                }

                liberar_ocorrencias(&ocorrencias);
                printf("\nPalavra removida com sucesso!\n");
                break;
            }

            case 10:
                if(texto.conteudo == NULL){
                    printf("\nNenhum texto carregado.\n");
                    break;
                }

                printf("\nDigite o caminho do arquivo de saida: ");
                if(!ler_linha(caminho, sizeof(caminho)))
                    break;

                if(salvar_texto_corrigido(&texto, caminho)){
                    printf("\nTexto salvo com sucesso!\n");
                }
                else{
                    printf("\nErro ao salvar o texto.\n");
                }
                break;

            case 11:{
                int escolha;

                do{
                    printf("\nHistorico de correcoes\n");
                    printf("1 - Listar historico\n");
                    printf("2 - Limpar historico\n");
                    printf("0 - Voltar ao menu principal\n");
                    printf("Escolha uma opcao: ");

                    escolha = ler_opcao();
                    if(feof(stdin))
                        break;

                    switch(escolha){
                        case 1:
                            listar_historico();
                            break;

                        case 2:
                            printf("\nDeseja excluir todo o historico?\n");
                            printf("1 - Confirmar\n");
                            printf("0 - Cancelar\n");
                            printf("Escolha uma opcao: ");

                            if(ler_opcao() == 1){
                                // Limpa o historico do disco e da memoria
                                if(remove("dados/historico.txt") == 0 || errno == ENOENT){
                                    liberar_historico();
                                    inicializar_historico();
                                    printf("\nHistorico limpo com sucesso!\n");
                                }
                                else{
                                    printf("\nErro ao excluir historico.\n");
                                }
                            }
                            else{
                                printf("\nExclusao cancelada.\n");
                            }
                            break;

                        case 0:
                            break;

                        default:
                            printf("\nOpcao invalida.\n");
                            break;
                    }
                }while(escolha != 0 && !feof(stdin));
                break;
            }

            case 12:
                printf("\nEncerrando o sistema...\n");
                break;

            case -1:
                printf("\nEntrada invalida.\n");
                break;

            default:
                printf("\nOpcao invalida.\n");
                break;
        }

        if(opcao != 12 && !feof(stdin)){
            char pausa[2];
            printf("\nPressione Enter para voltar ao menu...");
            ler_linha(pausa, sizeof(pausa));
        }
    }while(opcao != 12 && !feof(stdin));

    liberar_memoria_geral(&texto, &dicionario, &ocorrencias, &correcoes);
    return EXIT_SUCCESS;
}