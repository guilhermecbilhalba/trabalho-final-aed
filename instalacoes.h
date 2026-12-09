#ifndef INSTALACOES_H
#define INSTALACOES_H
#include <stddef.h>
#include "entidades.h"

typedef struct {
    Instalacao *raiz;
} Cadastro;

void cadastroInicia(Cadastro *c);
void cadastroLibera(Cadastro *c);
Instalacao *instalacaoBusca(const Cadastro *c, long uc);
int instalacaoInsere(Cadastro *c, long uc, TipoInstalacao tipo, const char *titular);
int instalacaoRemove(Cadastro *c, long uc);
void instalacaoDesliga(Instalacao *instalacao);
void instalacaoReliga(Instalacao *instalacao);
void instalacaoImprime(const Instalacao *i);
void listaSemEnergia(const Cadastro *c);
void listaPorTipo(const Cadastro *c, TipoInstalacao tipo);

#endif
