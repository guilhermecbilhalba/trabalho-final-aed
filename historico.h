#ifndef HISTORICO_H
#define HISTORICO_H
#include "equipes.h"

#define POR_PAGINA 5

typedef struct Historico Historico;

struct Historico {
    Chamado *pilha, *auxiliar;
    int pagina;
};

typedef enum { POR_EQUIPE, POR_UC, CANCELADOS, POR_TIPO } Filtro;

void historicoInicia(Historico *h);
void historicoLibera(Historico *h);
int encerraAtendimento(Historico *h, Equipes *e, Cadastro *cad, const char *nome);
int cancelaChamado(Historico *h, Central *c, Cadastro *cad, long uc);
void historicoMostra(Historico *h, int passo);
void historicoConsulta(Historico *h, Filtro f, const char *nome, long valor);

#endif
