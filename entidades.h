#ifndef ENTIDADES_H
#define ENTIDADES_H

#define TAM_NOME 64

typedef enum { RESIDENCIAL, COMERCIAL, INDUSTRIAL, ESSENCIAL } TipoInstalacao;
typedef enum { FIO_CAIDO, POSTE, TRANSFORMADOR, FALTA_ENERGIA } TipoChamado;
typedef enum { ABERTO, EM_ATENDIMENTO, CONCLUIDO, CANCELADO } StatusChamado;
typedef enum { LINHA_VIVA, REDE } TipoEquipe;

typedef struct Chamado {
    long uc;
    TipoChamado tipo;
    int urgencia;
    StatusChamado status;
    char equipe[TAM_NOME];
    struct Chamado *ant, *prox;
} Chamado;

/* Cada instalação fica uma única vez na AVL, ordenada pela UC. */
typedef struct Instalacao {
    long uc;
    char titular[TAM_NOME];
    TipoInstalacao tipo;
    int semEnergia;
    Chamado *ativo;
    struct Instalacao *esq, *dir;
    int altura;
} Instalacao;

/* A lista mantém as equipes; a ordem marca há quanto tempo cada uma está livre. */
typedef struct Equipe {
    char nome[TAM_NOME];
    TipoEquipe tipo;
    Chamado *chamado;
    unsigned long ordemDisponivel;
    struct Equipe *prox;
} Equipe;

extern const char *NOME_INST[4];
extern const char *NOME_CHAM[4];
extern const char *NOME_STATUS[4];
extern const char *NOME_EQUIPE[2];

void imprimeChamado(const Chamado *c);

#endif
