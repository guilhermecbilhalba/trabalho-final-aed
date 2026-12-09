#ifndef EQUIPES_H
#define EQUIPES_H
#include "chamados.h"

typedef struct {
    Equipe *inicio, *fim;
    unsigned long proximaOrdemDisponivel;
} Equipes;

void equipesInicia(Equipes *e);
void equipesLibera(Equipes *e);
int equipeCadastra(Equipes *e, const char *nome, TipoEquipe tipo);
Equipe *equipeBusca(const Equipes *e, const char *nome);
void equipeDisponibiliza(Equipes *e, Equipe *q);
Equipe *despacha(Equipes *e, Central *c);
void equipeImprime(const Equipe *q);
void equipesLista(const Equipes *e);
void equipesDisponiveis(const Equipes *e);
void equipesOcupadas(const Equipes *e);

#endif
