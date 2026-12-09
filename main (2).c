/* main.c - menu da Central de Despacho.
   Cada opção do menu lê os dados do usuário com printf/fgets e chama
   direto a função do módulo correspondente (AVL, filas, lista, pilhas). */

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

/* As quatro estruturas da central ficam aqui, visíveis para todo o main.c. */
static Cadastro cadastro;    /* AVL de instalações */
static Central central;      /* filas de chamados por urgência */
static Equipes equipes;      /* lista de equipes */
static Historico historico;  /* pilhas do histórico */

/* De onde o programa lê as respostas: do teclado ou do arquivo de dados. */
static FILE *entrada;

/* ---------- Leitura de dados ---------- */

/* Mostra a pergunta e lê uma linha de texto (sem o Enter no final). */
static void lerTexto(const char *pergunta, char *texto, int tamanho) {
    printf("%s", pergunta);
    fflush(stdout);
    if (!fgets(texto, tamanho, entrada)) {
        texto[0] = '\0';
        return;
    }
    texto[strcspn(texto, "\r\n")] = '\0';
}

/* Lê um número inteiro longo (usado para a UC). Devolve 1 se deu certo. */
static int lerNumero(const char *pergunta, long *numero) {
    char linha[80];
    lerTexto(pergunta, linha, sizeof linha);
    return sscanf(linha, "%ld", numero) == 1;
}

/* Lê a opção do menu. Devolve -1 se acabou a entrada e 99 se não for número. */
static int lerOpcao(const char *pergunta) {
    char linha[80];
    int opcao;
    printf("%s", pergunta);
    fflush(stdout);
    if (!fgets(linha, sizeof linha, entrada))
        return -1;
    if (sscanf(linha, "%d", &opcao) != 1)
        return 99;
    return opcao;
}

/* Procura o texto numa lista de nomes e devolve a posição (ou -1). */
static int encontraOpcao(const char *texto, const char *opcoes[], int quantidade) {
    for (int i = 0; i < quantidade; i++)
        if (strcmp(texto, opcoes[i]) == 0)
            return i;
    return -1;
}

/* Lê UC, tipo e titular. Devolve 1 se os três estão válidos. */
static int lerDadosInstalacao(long *uc, int *tipo, char *titular) {
    char tipoTexto[80];
    int ucValida = lerNumero("Numero da UC: ", uc);
    lerTexto("Tipo (residencial, comercial, industrial ou essencial): ",
             tipoTexto, sizeof tipoTexto);
    lerTexto("Titular: ", titular, TAM_NOME);
    *tipo = encontraOpcao(tipoTexto, NOME_INST, 4);
    if (!ucValida || *tipo < 0 || titular[0] == '\0') {
        printf("Dados invalidos.\n");
        return 0;
    }
    return 1;
}

/* ---------- Instalações ---------- */

static void cadastrarInstalacao(void) {
    long uc;
    int tipo;
    char titular[TAM_NOME];
    if (!lerDadosInstalacao(&uc, &tipo, titular))
        return;
    if (instalacaoInsere(&cadastro, uc, tipo, titular))
        printf("Cadastrada.\n");
    else
        printf("UC ja existe.\n");
}

static void atualizarInstalacao(void) {
    long uc;
    int tipo;
    char titular[TAM_NOME];
    if (!lerDadosInstalacao(&uc, &tipo, titular))
        return;
    Instalacao *instalacao = instalacaoBusca(&cadastro, uc);
    if (!instalacao) {
        printf("UC nao encontrada.\n");
        return;
    }
    instalacao->tipo = tipo;
    snprintf(instalacao->titular, TAM_NOME, "%s", titular);
    printf("Atualizada.\n");
}

static void removerInstalacao(void) {
    long uc;
    if (!lerNumero("Numero da UC: ", &uc)) {
        printf("UC invalida.\n");
        return;
    }
    int resultado = instalacaoRemove(&cadastro, uc);
    if (resultado == 1)
        printf("Removida.\n");
    else if (resultado == -1)
        printf("UC tem chamado ativo.\n");
    else
        printf("UC nao encontrada.\n");
}

static void consultarInstalacao(void) {
    long uc;
    if (!lerNumero("Numero da UC: ", &uc)) {
        printf("UC invalida.\n");
        return;
    }
    Instalacao *instalacao = instalacaoBusca(&cadastro, uc);
    if (instalacao)
        instalacaoImprime(instalacao);
    else
        printf("UC nao encontrada.\n");
}

static void listarPorTipo(void) {
    char texto[80];
    lerTexto("Tipo da instalacao: ", texto, sizeof texto);
    int tipo = encontraOpcao(texto, NOME_INST, 4);
    if (tipo < 0)
        printf("Tipo invalido.\n");
    else
        listaPorTipo(&cadastro, tipo);
}

static void menuInstalacoes(void) {
    printf("\n1. Cadastrar instalacao\n");
    printf("2. Atualizar instalacao\n");
    printf("3. Remover instalacao\n");
    printf("4. Consultar instalacao\n");
    printf("5. Listar instalacoes sem energia\n");
    printf("6. Listar por tipo\n");
    printf("0. Voltar\n");

    switch (lerOpcao("Escolha: ")) {
    case 0: break;
    case 1: cadastrarInstalacao(); break;
    case 2: atualizarInstalacao(); break;
    case 3: removerInstalacao(); break;
    case 4: consultarInstalacao(); break;
    case 5: listaSemEnergia(&cadastro); break;
    case 6: listarPorTipo(); break;
    default: printf("Opcao invalida.\n");
    }
}

/* ---------- Equipes ---------- */

static void cadastrarEquipe(void) {
    char tipoTexto[80], nome[TAM_NOME];
    lerTexto("Tipo de equipe (viva ou rede): ", tipoTexto, sizeof tipoTexto);
    lerTexto("Nome da equipe: ", nome, sizeof nome);
    int tipo = encontraOpcao(tipoTexto, NOME_EQUIPE, 2);
    if (tipo < 0 || nome[0] == '\0') {
        printf("Dados invalidos.\n");
        return;
    }
    if (equipeCadastra(&equipes, nome, tipo))
        printf("Cadastrada.\n");
    else
        printf("Nome ja existe.\n");
}

static void consultarEquipe(void) {
    char nome[TAM_NOME];
    lerTexto("Nome da equipe: ", nome, sizeof nome);
    Equipe *equipe = equipeBusca(&equipes, nome);
    if (equipe)
        equipeImprime(equipe);
    else
        printf("Equipe nao encontrada.\n");
}

/* Mostra o chamado ativo de uma UC (e a equipe que está nele). */
static void verChamadoDaUc(void) {
    long uc;
    if (!lerNumero("Numero da UC: ", &uc)) {
        printf("UC invalida.\n");
        return;
    }
    Instalacao *instalacao = instalacaoBusca(&cadastro, uc);
    if (!instalacao)
        printf("UC nao encontrada.\n");
    else if (instalacao->ativo)
        imprimeChamado(instalacao->ativo);
    else
        printf("Sem chamado ativo.\n");
}

static void menuEquipes(void) {
    printf("\n1. Cadastrar equipe\n");
    printf("2. Listar equipes\n");
    printf("3. Listar equipes livres\n");
    printf("4. Listar equipes ocupadas\n");
    printf("5. Consultar equipe\n");
    printf("6. Ver chamado de uma UC\n");
    printf("0. Voltar\n");

    switch (lerOpcao("Escolha: ")) {
    case 0: break;
    case 1: cadastrarEquipe(); break;
    case 2: equipesLista(&equipes); break;
    case 3: equipesDisponiveis(&equipes); break;
    case 4: equipesOcupadas(&equipes); break;
    case 5: consultarEquipe(); break;
    case 6: verChamadoDaUc(); break;
    default: printf("Opcao invalida.\n");
    }
}

/* ---------- Chamados ---------- */

static void abrirChamado(void) {
    long uc;
    char tipoTexto[80];
    int ucValida = lerNumero("Numero da UC: ", &uc);
    lerTexto("Tipo (fio, poste, transformador ou falta): ",
             tipoTexto, sizeof tipoTexto);
    int tipo = encontraOpcao(tipoTexto, NOME_CHAM, 4);
    if (!ucValida || tipo < 0) {
        printf("Dados invalidos.\n");
        return;
    }

    int resultado = chamadoAbre(&central, &cadastro, uc, tipo);
    if (resultado == 1)
        printf("Chamado aberto.\n");
    else if (resultado == 2)
        printf("Chamado ja existia: urgencia elevada.\n");
    else if (resultado == 0)
        printf("A solicitacao ja foi aberta.\n");
    else
        printf("UC nao encontrada.\n");
}

static void cancelarChamado(void) {
    long uc;
    if (!lerNumero("Numero da UC: ", &uc)) {
        printf("UC invalida.\n");
        return;
    }
    int resultado = cancelaChamado(&historico, &central, &cadastro, uc);
    if (resultado == 1)
        printf("Cancelado.\n");
    else if (resultado == -1)
        printf("Ja esta em atendimento.\n");
    else
        printf("Nao ha chamado para essa UC.\n");
}

static void despacharChamado(void) {
    /* Antes de despachar, anota se havia algum chamado esperando. */
    int haviaChamado = 0;
    for (int nivel = 0; nivel < NIVEIS; nivel++)
        if (central.fila[nivel].inicio)
            haviaChamado = 1;

    Equipe *equipe = despacha(&equipes, &central);
    if (equipe)
        equipeImprime(equipe);
    else if (haviaChamado)
        printf("Sem equipe adequada; chamados continuam na fila.\n");
    else
        printf("Nao ha chamado pendente.\n");
}

static void encerrarAtendimento(void) {
    char nome[TAM_NOME];
    lerTexto("Nome da equipe: ", nome, sizeof nome);
    if (encerraAtendimento(&historico, &equipes, &cadastro, nome))
        printf("Atendimento encerrado.\n");
    else
        printf("Equipe inexistente ou disponivel.\n");
}

static void menuChamados(void) {
    printf("\n1. Abrir chamado\n");
    printf("2. Cancelar chamado\n");
    printf("3. Ver proximo chamado\n");
    printf("4. Listar chamados pendentes\n");
    printf("5. Despachar chamado\n");
    printf("6. Encerrar atendimento\n");
    printf("0. Voltar\n");

    switch (lerOpcao("Escolha: ")) {
    case 0: break;
    case 1: abrirChamado(); break;
    case 2: cancelarChamado(); break;
    case 3: centralProximo(&central); break;
    case 4: centralLista(&central); break;
    case 5: despacharChamado(); break;
    case 6: encerrarAtendimento(); break;
    default: printf("Opcao invalida.\n");
    }
}

/* ---------- Histórico ---------- */

static void historicoPorEquipe(void) {
    char nome[TAM_NOME];
    lerTexto("Nome da equipe: ", nome, sizeof nome);
    historicoConsulta(&historico, POR_EQUIPE, nome, 0);
}

static void historicoPorUc(void) {
    long uc;
    if (lerNumero("Numero da UC: ", &uc))
        historicoConsulta(&historico, POR_UC, "", uc);
    else
        printf("UC invalida.\n");
}

static void historicoPorTipo(void) {
    char texto[80];
    lerTexto("Tipo de chamado: ", texto, sizeof texto);
    int tipo = encontraOpcao(texto, NOME_CHAM, 4);
    if (tipo < 0)
        printf("Tipo invalido.\n");
    else
        historicoConsulta(&historico, POR_TIPO, "", tipo);
}

static void menuHistorico(void) {
    printf("\n1. Mostrar historico\n");
    printf("2. Proxima pagina\n");
    printf("3. Pagina anterior\n");
    printf("4. Buscar por equipe\n");
    printf("5. Buscar por UC\n");
    printf("6. Listar cancelados\n");
    printf("7. Buscar por tipo\n");
    printf("0. Voltar\n");

    switch (lerOpcao("Escolha: ")) {
    case 0: break;
    case 1: historicoMostra(&historico, 0); break;   /* volta para a página 1 */
    case 2: historicoMostra(&historico, 1); break;   /* avança uma página */
    case 3: historicoMostra(&historico, -1); break;  /* volta uma página */
    case 4: historicoPorEquipe(); break;
    case 5: historicoPorUc(); break;
    case 6: historicoConsulta(&historico, CANCELADOS, "", 0); break;
    case 7: historicoPorTipo(); break;
    default: printf("Opcao invalida.\n");
    }
}

/* ---------- Programa principal ---------- */

/* Repete o menu principal até o usuário sair (0) ou a entrada acabar. */
static void rodaMenuPrincipal(void) {
    while (1) {
        printf("\n=== Central de Despacho ===\n");
        printf("1. Instalacoes\n");
        printf("2. Equipes\n");
        printf("3. Chamados\n");
        printf("4. Historico\n");
        printf("0. Sair\n");

        int area = lerOpcao("Escolha uma area: ");
        if (area == 0 || area == -1)
            return;
        if (area == 1)
            menuInstalacoes();
        else if (area == 2)
            menuEquipes();
        else if (area == 3)
            menuChamados();
        else if (area == 4)
            menuHistorico();
        else
            printf("Opcao invalida.\n");
    }
}

/* Esconde tudo que o programa imprime (usado ao carregar o arquivo de dados).
   Devolve a saída original para poder restaurar depois. */
static int escondeSaida(void) {
    fflush(stdout);
    int original = DUPLICA(1);
    int nulo = ABRE_NULO();
    REDIRECIONA(nulo, 1);
    FECHA(nulo);
    return original;
}

static void mostraSaida(int original) {
    fflush(stdout);
    REDIRECIONA(original, 1);
    FECHA(original);
}

int main(int argc, char **argv) {
    cadastroInicia(&cadastro);
    centralInicia(&central);
    equipesInicia(&equipes);
    historicoInicia(&historico);
    entrada = stdin;

    /* Uso: ./central dados.txt
       Primeiro carrega o arquivo (sem mostrar nada na tela) e depois
       continua pelo teclado. */
    if (argc > 1) {
        FILE *arquivo = fopen(argv[1], "r");
        if (!arquivo) {
            perror(argv[1]);
            return 1;
        }
        int saidaOriginal = escondeSaida();
        entrada = arquivo;
        rodaMenuPrincipal();
        mostraSaida(saidaOriginal);
        fclose(arquivo);
        entrada = stdin;
        printf("Dados carregados de %s.\n", argv[1]);
    }

    rodaMenuPrincipal();

    historicoLibera(&historico);
    equipesLibera(&equipes);
    centralLibera(&central);
    cadastroLibera(&cadastro);
    return 0;
}
