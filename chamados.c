#include <stdio.h>
#include <stdlib.h>
#include "chamados.h"

void centralInicia(Central *central) {
    for (int nivel = 0; nivel < NIVEIS; nivel++)
        central->fila[nivel].inicio = central->fila[nivel].fim = NULL;
}

void centralLibera(Central *central) {
    for (int nivel = 0; nivel < NIVEIS; nivel++) {
        Chamado *chamado = central->fila[nivel].inicio;
        while (chamado) {
            Chamado *proximo = chamado->prox;
            free(chamado);
            chamado = proximo;
        }
    }
    centralInicia(central);
}

void centralInsere(Central *central, Chamado *chamado) {
    /* Cada urgência tem sua própria fila; novos chamados entram no fim. */
    Fila *fila = &central->fila[chamado->urgencia - 1];
    chamado->prox = NULL;
    chamado->ant = fila->fim;
    if (fila->fim)
        fila->fim->prox = chamado;
    else
        fila->inicio = chamado;
    fila->fim = chamado;
}

void centralRetira(Central *central, Chamado *chamado) {
    Fila *fila = &central->fila[chamado->urgencia - 1];
    if (chamado->ant)
        chamado->ant->prox = chamado->prox;
    else
        fila->inicio = chamado->prox;
    if (chamado->prox)
        chamado->prox->ant = chamado->ant;
    else
        fila->fim = chamado->ant;
    chamado->ant = chamado->prox = NULL;
}

static int urgenciaDe(TipoChamado tipo, TipoInstalacao inst) {
    if (tipo == FIO_CAIDO)
        return 1;
    if (inst == ESSENCIAL)
        return 2;
    return 3;
}

int chamadoAbre(Central *c, Cadastro *cad, long uc, TipoChamado tipo) {
    Instalacao *i = instalacaoBusca(cad, uc);
    if (!i)
        return -1;

    Chamado *chamado = i->ativo;
    if (chamado) {
        if (chamado->status == ABERTO && tipo == FIO_CAIDO &&
            chamado->tipo != FIO_CAIDO) {
            centralRetira(c, chamado);
            chamado->tipo = FIO_CAIDO;
            chamado->urgencia = 1;
            centralInsere(c, chamado);
            return 2;
        }
        return 0;
    }

    chamado = calloc(1, sizeof(Chamado));
    if (!chamado) {
        fprintf(stderr, "Sem memoria.\n");
        exit(1);
    }
    chamado->uc = uc;
    chamado->tipo = tipo;
    chamado->urgencia = urgenciaDe(tipo, i->tipo);
    chamado->status = ABERTO;
    centralInsere(c, chamado);
    i->ativo = chamado;
    instalacaoDesliga(i);
    return 1;
}

void centralProximo(const Central *central) {
    for (int nivel = 0; nivel < NIVEIS; nivel++)
        if (central->fila[nivel].inicio) {
            imprimeChamado(central->fila[nivel].inicio);
            return;
        }
    printf("Nenhum chamado pendente.\n");
}

void centralLista(const Central *central) {
    size_t total = 0;
    for (int nivel = 0; nivel < NIVEIS; nivel++)
        for (Chamado *chamado = central->fila[nivel].inicio; chamado;
             chamado = chamado->prox) {
            imprimeChamado(chamado);
            total++;
        }
    printf("Pendentes: %zu\n", total);
}
