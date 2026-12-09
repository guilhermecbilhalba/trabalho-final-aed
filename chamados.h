#ifndef CHAMADOS_H
#define CHAMADOS_H
#include "instalacoes.h"

#define NIVEIS 3

typedef struct {
    Chamado *inicio, *fim;
} Fila;

typedef struct {
    /* Índices 0, 1 e 2 representam urgências 1, 2 e 3. */
    Fila fila[NIVEIS];
} Central;

void centralInicia(Central *c);
void centralLibera(Central *c);
void centralInsere(Central *c, Chamado *ch);
void centralRetira(Central *c, Chamado *ch);
int chamadoAbre(Central *c, Cadastro *cad, long uc, TipoChamado tipo);
void centralProximo(const Central *c);
void centralLista(const Central *c);

#endif
