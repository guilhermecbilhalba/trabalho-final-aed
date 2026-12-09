#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include "historico.h"

/* No Windows e no Linux as funções de arquivo têm nomes diferentes. */
#ifdef _WIN32
#include <io.h>
#define DUPLICA _dup
#define REDIRECIONA _dup2
#define FECHA _close
#define ABRE_NULO() _open("NUL", _O_WRONLY)
#else
#include <unistd.h>
#define DUPLICA dup
#define REDIRECIONA dup2
#define FECHA close
#define ABRE_NULO() open("/dev/null", O_WRONLY)
#endif

/* De onde o programa lê os comandos: do arquivo de dados ou do teclado. */
static FILE *entrada;

/* Guarda a saída da tela e manda tudo para o "nulo" (some da tela). */
static int silenciaSaida(void) {
    fflush(stdout);
    int salva = DUPLICA(1);
    int nulo = ABRE_NULO();
    REDIRECIONA(nulo, 1);
    FECHA(nulo);
    return salva;
}

/* Devolve a saída para a tela. */
static void restauraSaida(int salva) {
    fflush(stdout);
    REDIRECIONA(salva, 1);
    FECHA(salva);
}

static int encontraOpcao(const char *texto, const char *opcoes[], int quantidade) {
    for (int posicao = 0; posicao < quantidade; posicao++) {
        if (strcmp(texto, opcoes[posicao]) == 0) {
            return posicao;
        }
    }
    return -1;
}

typedef struct {
    Cadastro *cadastro;
    Central *central;
    Equipes *equipes;
    Historico *historico;
} Contexto;

typedef int (*AcaoComando)(Contexto *, const char *, const char *);

typedef struct {
    const char *nome;
    AcaoComando executar;
} Comando;

static int comandoInstalacao(Contexto *contexto, const char *comando,
                             const char *argumentos) {
    long uc;
    char tipoTexto[32];
    char titular[TAM_NOME];
    int tipo;

    if (sscanf(argumentos, "%ld %31s %63[^\n]", &uc, tipoTexto, titular) != 3 ||
        (tipo = encontraOpcao(tipoTexto, NOME_INST, 4)) < 0) {
        printf("Dados invalidos.\n");
        return 1;
    }

    if (strcmp(comando, "inst") == 0) {
        printf(instalacaoInsere(contexto->cadastro, uc, tipo, titular)
                   ? "Cadastrada.\n" : "UC ja existe.\n");
        return 1;
    }

    Instalacao *instalacao = instalacaoBusca(contexto->cadastro, uc);
    if (instalacao) {
        instalacao->tipo = tipo;
        snprintf(instalacao->titular, TAM_NOME, "%s", titular);
    }
    printf(instalacao ? "Atualizada.\n" : "UC nao encontrada.\n");
    return 1;
}

static int comandoRemove(Contexto *contexto, const char *nome,
                         const char *argumentos) {
    (void)nome;
    long uc;
    int resultado = sscanf(argumentos, "%ld", &uc) == 1
                        ? instalacaoRemove(contexto->cadastro, uc) : 0;
    printf(resultado == 1 ? "Removida.\n" : resultado == -1
                              ? "UC tem chamado ativo.\n"
                              : "UC nao encontrada.\n");
    return 1;
}

static int comandoConsultaUc(Contexto *contexto, const char *comando,
                             const char *argumentos) {
    long uc;
    if (sscanf(argumentos, "%ld", &uc) != 1) {
        printf("UC invalida.\n");
        return 1;
    }
    Instalacao *instalacao = instalacaoBusca(contexto->cadastro, uc);
    if (!instalacao)
        printf("UC nao encontrada.\n");
    else if (strcmp(comando, "busca") == 0)
        instalacaoImprime(instalacao);
    else if (instalacao->ativo)
        imprimeChamado(instalacao->ativo);
    else
        printf("Sem chamado ativo.\n");
    return 1;
}

static int comandoSemEnergia(Contexto *contexto, const char *nome,
                             const char *argumentos) {
    (void)nome;
    (void)argumentos;
    listaSemEnergia(contexto->cadastro);
    return 1;
}

static int comandoTipoInstalacao(Contexto *contexto, const char *nome,
                                 const char *argumentos) {
    (void)nome;
    int tipo = encontraOpcao(argumentos, NOME_INST, 4);
    if (tipo >= 0)
        listaPorTipo(contexto->cadastro, tipo);
    else
        printf("Tipo invalido.\n");
    return 1;
}

static int comandoCadastraEquipe(Contexto *contexto, const char *nome,
                                 const char *argumentos) {
    (void)nome;
    char tipoTexto[32];
    char nomeEquipe[TAM_NOME];
    int tipo;
    if (sscanf(argumentos, "%31s %63[^\n]", tipoTexto, nomeEquipe) != 2 ||
        (tipo = encontraOpcao(tipoTexto, NOME_EQUIPE, 2)) < 0) {
        printf("Dados invalidos.\n");
    } else {
        printf(equipeCadastra(contexto->equipes, nomeEquipe, tipo)
                   ? "Cadastrada.\n" : "Nome ja existe.\n");
    }
    return 1;
}

static int comandoListaEquipes(Contexto *contexto, const char *nome,
                               const char *argumentos) {
    (void)nome;
    (void)argumentos;
    equipesLista(contexto->equipes);
    return 1;
}

static int comandoListaLivres(Contexto *contexto, const char *nome,
                              const char *argumentos) {
    (void)nome;
    (void)argumentos;
    equipesDisponiveis(contexto->equipes);
    return 1;
}

static int comandoListaOcupadas(Contexto *contexto, const char *nome,
                                const char *argumentos) {
    (void)nome;
    (void)argumentos;
    equipesOcupadas(contexto->equipes);
    return 1;
}

static int comandoConsultaEquipe(Contexto *contexto, const char *nome,
                                 const char *argumentos) {
    (void)nome;
    Equipe *equipe = equipeBusca(contexto->equipes, argumentos);
    if (equipe)
        equipeImprime(equipe);
    else
        printf("Equipe nao encontrada.\n");
    return 1;
}

static int comandoAbreChamado(Contexto *contexto, const char *nome,
                              const char *argumentos) {
    (void)nome;
    long uc;
    char tipoTexto[32];
    int tipo;
    if (sscanf(argumentos, "%ld %31s", &uc, tipoTexto) != 2 ||
        (tipo = encontraOpcao(tipoTexto, NOME_CHAM, 4)) < 0) {
        printf("Dados invalidos.\n");
        return 1;
    }

    int resultado = chamadoAbre(contexto->central, contexto->cadastro, uc, tipo);
    printf(resultado == 1   ? "Chamado aberto.\n"
           : resultado == 2 ? "Chamado ja existia: urgencia elevada.\n"
           : resultado == 0 ? "A solicitacao ja foi aberta.\n"
                            : "UC nao encontrada.\n");
    return 1;
}

static int comandoCancelaChamado(Contexto *contexto, const char *nome,
                                 const char *argumentos) {
    (void)nome;
    long uc;
    int resultado = sscanf(argumentos, "%ld", &uc) == 1
                        ? cancelaChamado(contexto->historico, contexto->central,
                                         contexto->cadastro, uc) : 0;
    printf(resultado == 1    ? "Cancelado.\n"
           : resultado == -1 ? "Ja esta em atendimento.\n"
                             : "Nao ha chamado para essa UC.\n");
    return 1;
}

static int comandoProximo(Contexto *contexto, const char *nome,
                          const char *argumentos) {
    (void)nome;
    (void)argumentos;
    centralProximo(contexto->central);
    return 1;
}

static int comandoPendentes(Contexto *contexto, const char *nome,
                            const char *argumentos) {
    (void)nome;
    (void)argumentos;
    centralLista(contexto->central);
    return 1;
}

static int comandoDespacha(Contexto *contexto, const char *nome,
                           const char *argumentos) {
    (void)nome;
    (void)argumentos;
    int haviaChamadoPendente = 0;
    for (int nivel = 0; nivel < NIVEIS; nivel++) {
        if (contexto->central->fila[nivel].inicio) {
            haviaChamadoPendente = 1;
            break;
        }
    }

    Equipe *equipe = despacha(contexto->equipes, contexto->central);
    if (equipe)
        equipeImprime(equipe);
    else if (haviaChamadoPendente)
        printf("Sem equipe adequada; chamados continuam na fila.\n");
    else
        printf("Nao ha chamado pendente.\n");
    return 1;
}

static int comandoEncerra(Contexto *contexto, const char *nome,
                          const char *argumentos) {
    (void)nome;
    printf(encerraAtendimento(contexto->historico, contexto->equipes,
                              contexto->cadastro, argumentos)
               ? "Atendimento encerrado.\n"
               : "Equipe inexistente ou disponivel.\n");
    return 1;
}

static int comandoPaginaHistorico(Contexto *contexto, const char *comando,
                                  const char *argumentos) {
    (void)argumentos;
    int passo = strcmp(comando, "avanca") == 0 ? 1
                : strcmp(comando, "volta") == 0 ? -1 : 0;
    historicoMostra(contexto->historico, passo);
    return 1;
}

static int comandoHistoricoPorEquipe(Contexto *contexto, const char *nome,
                                     const char *argumentos) {
    (void)nome;
    historicoConsulta(contexto->historico, POR_EQUIPE, argumentos, 0);
    return 1;
}

static int comandoHistoricoPorUc(Contexto *contexto, const char *nome,
                                 const char *argumentos) {
    (void)nome;
    long uc;
    if (sscanf(argumentos, "%ld", &uc) == 1)
        historicoConsulta(contexto->historico, POR_UC, "", uc);
    else
        printf("UC invalida.\n");
    return 1;
}

static int comandoHistoricoCancelados(Contexto *contexto, const char *nome,
                                      const char *argumentos) {
    (void)nome;
    (void)argumentos;
    historicoConsulta(contexto->historico, CANCELADOS, "", 0);
    return 1;
}

static int comandoHistoricoPorTipo(Contexto *contexto, const char *nome,
                                   const char *argumentos) {
    (void)nome;
    int tipo = encontraOpcao(argumentos, NOME_CHAM, 4);
    if (tipo >= 0)
        historicoConsulta(contexto->historico, POR_TIPO, "", tipo);
    else
        printf("Tipo invalido.\n");
    return 1;
}

static int executaComando(Contexto *contexto, const Comando comandos[],
                          size_t quantidade, const char *nome,
                          const char *argumentos) {
    for (size_t posicao = 0; posicao < quantidade; posicao++) {
        if (strcmp(nome, comandos[posicao].nome) == 0)
            return comandos[posicao].executar(contexto, nome, argumentos);
    }
    printf("Opcao invalida.\n");
    return 1;
}

static int leOpcao(const char *pergunta) {
    char linha[80];
    int opcao;
    printf("%s", pergunta);
    fflush(stdout);
    if (!fgets(linha, sizeof linha, entrada))
        return -1;
    return sscanf(linha, "%d", &opcao) == 1 ? opcao : -1;
}

static void leCampo(const char *pergunta, char *campo, size_t tamanho) {
    printf("%s", pergunta);
    fflush(stdout);
    if (!fgets(campo, (int)tamanho, entrada)) {
        campo[0] = '\0';
        return;
    }
    campo[strcspn(campo, "\r\n")] = '\0';
}

static void mostraMenuPrincipal(void) {
    puts("\n=== Central de Despacho ===");
    puts("1. Instalacoes");
    puts("2. Equipes");
    puts("3. Chamados");
    puts("4. Historico");
    puts("0. Sair");
}

static int executaMenu(Contexto *contexto, const Comando comandos[],
                       size_t quantidade, int grupo) {
    static const char *menus[][8] = {
        {"", "Cadastrar instalacao", "Atualizar instalacao", "Remover instalacao",
         "Consultar instalacao", "Listar instalacoes sem energia", "Listar por tipo"},
        {"", "Cadastrar equipe", "Listar equipes", "Listar equipes livres",
         "Listar equipes ocupadas", "Consultar equipe", "Ver chamado de uma UC"},
        {"", "Abrir chamado", "Cancelar chamado", "Ver proximo chamado",
         "Listar chamados pendentes", "Despachar chamado", "Encerrar atendimento"},
        {"", "Mostrar historico", "Proxima pagina", "Pagina anterior",
         "Buscar por equipe", "Buscar por UC", "Listar cancelados",
         "Buscar por tipo"}
    };
    int maximo = grupo == 4 ? 7 : 6;
    puts("");
    for (int opcao = 1; opcao <= maximo; opcao++)
        printf("%d. %s\n", opcao, menus[grupo - 1][opcao]);
    puts("0. Voltar");
    int opcao = leOpcao("Escolha: ");
    if (opcao == 0)
        return 1;
    if (opcao < 1 || opcao > maximo) {
        puts("Opcao invalida.");
        return 1;
    }

    char nome[32] = "";
    char argumentos[200] = "";
    char primeiro[80], segundo[80], terceiro[TAM_NOME];

    if (grupo == 1) {
        switch (opcao) {
        case 1: case 2:
            leCampo("Numero da UC: ", primeiro, sizeof primeiro);
            leCampo("Tipo (residencial, comercial, industrial ou essencial): ",
                    segundo, sizeof segundo);
            leCampo("Titular: ", terceiro, sizeof terceiro);
            snprintf(argumentos, sizeof argumentos, "%.20s %.31s %.63s",
                     primeiro, segundo, terceiro);
            strcpy(nome, opcao == 1 ? "inst" : "atualiza");
            break;
        case 3: case 4:
            leCampo("Numero da UC: ", primeiro, sizeof primeiro);
            strcpy(nome, opcao == 3 ? "remove" : "busca");
            snprintf(argumentos, sizeof argumentos, "%s", primeiro);
            break;
        case 5: strcpy(nome, "sem"); break;
        case 6:
            leCampo("Tipo da instalacao: ", primeiro, sizeof primeiro);
            strcpy(nome, "tipo");
            snprintf(argumentos, sizeof argumentos, "%s", primeiro);
            break;
        }
    } else if (grupo == 2) {
        switch (opcao) {
        case 1:
            leCampo("Tipo de equipe (viva ou rede): ", primeiro, sizeof primeiro);
            leCampo("Nome da equipe: ", terceiro, sizeof terceiro);
            strcpy(nome, "equipe");
            snprintf(argumentos, sizeof argumentos, "%s %s", primeiro, terceiro);
            break;
        case 2: strcpy(nome, "equipes"); break;
        case 3: strcpy(nome, "livres"); break;
        case 4: strcpy(nome, "ocupadas"); break;
        case 5:
            leCampo("Nome da equipe: ", terceiro, sizeof terceiro);
            strcpy(nome, "consulta");
            snprintf(argumentos, sizeof argumentos, "%s", terceiro);
            break;
        case 6:
            leCampo("Numero da UC: ", primeiro, sizeof primeiro);
            strcpy(nome, "quem");
            snprintf(argumentos, sizeof argumentos, "%s", primeiro);
            break;
        }
    } else if (grupo == 3) {
        switch (opcao) {
        case 1:
            leCampo("Numero da UC: ", primeiro, sizeof primeiro);
            leCampo("Tipo (fio, poste, transformador ou falta): ",
                    segundo, sizeof segundo);
            strcpy(nome, "abre");
            snprintf(argumentos, sizeof argumentos, "%s %s", primeiro, segundo);
            break;
        case 2:
            leCampo("Numero da UC: ", primeiro, sizeof primeiro);
            strcpy(nome, "cancela");
            snprintf(argumentos, sizeof argumentos, "%s", primeiro);
            break;
        case 3: strcpy(nome, "proximo"); break;
        case 4: strcpy(nome, "pendentes"); break;
        case 5: strcpy(nome, "despacha"); break;
        case 6:
            leCampo("Nome da equipe: ", terceiro, sizeof terceiro);
            strcpy(nome, "encerra");
            snprintf(argumentos, sizeof argumentos, "%s", terceiro);
            break;
        }
    } else {
        switch (opcao) {
        case 1: strcpy(nome, "hist"); break;
        case 2: strcpy(nome, "avanca"); break;
        case 3: strcpy(nome, "volta"); break;
        case 4:
            leCampo("Nome da equipe: ", terceiro, sizeof terceiro);
            strcpy(nome, "h_equipe");
            snprintf(argumentos, sizeof argumentos, "%s", terceiro);
            break;
        case 5:
            leCampo("Numero da UC: ", primeiro, sizeof primeiro);
            strcpy(nome, "h_uc");
            snprintf(argumentos, sizeof argumentos, "%s", primeiro);
            break;
        case 6: strcpy(nome, "h_cancelados"); break;
        case 7:
            leCampo("Tipo de chamado: ", primeiro, sizeof primeiro);
            strcpy(nome, "h_tipo");
            snprintf(argumentos, sizeof argumentos, "%s", primeiro);
            break;
        }
    }

    executaComando(contexto, comandos, quantidade, nome, argumentos);
    return 1;
}

/* Menu principal: repete até o usuário sair (0) ou acabar a entrada. */
static void rodaMenu(Contexto *contexto, const Comando comandos[],
                     size_t totalComandos) {
    int continuar = 1;
    while (continuar) {
        mostraMenuPrincipal();
        int grupo = leOpcao("Escolha uma area: ");
        if (grupo < 0)
            break;
        if (grupo == 0) {
            continuar = 0;
        } else if (grupo <= 4) {
            executaMenu(contexto, comandos, totalComandos, grupo);
        } else {
            puts("Opcao invalida.");
        }
    }
}

int main(int argc, char **argv) {
    Cadastro cadastro;
    Central central;
    Equipes equipes;
    Historico historico;
    cadastroInicia(&cadastro);
    centralInicia(&central);
    equipesInicia(&equipes);
    historicoInicia(&historico);

    Contexto contexto = {&cadastro, &central, &equipes, &historico};
    const Comando comandos[] = {
        {"inst", comandoInstalacao}, {"atualiza", comandoInstalacao},
        {"remove", comandoRemove}, {"busca", comandoConsultaUc},
        {"quem", comandoConsultaUc}, {"sem", comandoSemEnergia},
        {"tipo", comandoTipoInstalacao}, {"equipe", comandoCadastraEquipe},
        {"equipes", comandoListaEquipes}, {"livres", comandoListaLivres},
        {"ocupadas", comandoListaOcupadas}, {"consulta", comandoConsultaEquipe},
        {"abre", comandoAbreChamado}, {"cancela", comandoCancelaChamado},
        {"proximo", comandoProximo}, {"pendentes", comandoPendentes},
        {"despacha", comandoDespacha}, {"encerra", comandoEncerra},
        {"hist", comandoPaginaHistorico}, {"avanca", comandoPaginaHistorico},
        {"volta", comandoPaginaHistorico},
        {"h_equipe", comandoHistoricoPorEquipe},
        {"h_uc", comandoHistoricoPorUc},
        {"h_cancelados", comandoHistoricoCancelados},
        {"h_tipo", comandoHistoricoPorTipo}
    };

    size_t totalComandos = sizeof comandos / sizeof comandos[0];
    entrada = stdin;

    /* Se passaram um arquivo (./central dados.txt), carrega ele primeiro,
       sem mostrar nada na tela, e depois continua pelo teclado. */
    if (argc > 1) {
        FILE *arquivo = fopen(argv[1], "r");
        if (!arquivo) {
            perror(argv[1]);
            return 1;
        }
        int saidaSalva = silenciaSaida();
        entrada = arquivo;
        rodaMenu(&contexto, comandos, totalComandos);
        restauraSaida(saidaSalva);
        fclose(arquivo);
        entrada = stdin;
        printf("Dados carregados de %s.\n", argv[1]);
    }

    rodaMenu(&contexto, comandos, totalComandos);

    historicoLibera(&historico);
    equipesLibera(&equipes);
    centralLibera(&central);
    cadastroLibera(&cadastro);
    return 0;
}
