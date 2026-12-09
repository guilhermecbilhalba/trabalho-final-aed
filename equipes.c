#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "equipes.h"

void equipesInicia(Equipes *equipes) {
    equipes->inicio = NULL;
    equipes->fim = NULL;
    equipes->proximaOrdemDisponivel = 0;
}

void equipesLibera(Equipes *equipes) {
    Equipe *equipe = equipes->inicio;
    while (equipe) {
        Equipe *proxima = equipe->prox;
        free(equipe->chamado);
        free(equipe);
        equipe = proxima;
    }
    equipesInicia(equipes);
}

Equipe *equipeBusca(const Equipes *equipes, const char *nome) {
    for (Equipe *equipe = equipes->inicio; equipe; equipe = equipe->prox)
        if (strcmp(nome, equipe->nome) == 0)
            return equipe;
    return NULL;
}

void equipeDisponibiliza(Equipes *equipes, Equipe *equipe) {
    equipe->chamado = NULL;
    equipe->ordemDisponivel = ++equipes->proximaOrdemDisponivel;
}

int equipeCadastra(Equipes *equipes, const char *nome, TipoEquipe tipo) {
    if (equipeBusca(equipes, nome))
        return 0;

    Equipe *nova = calloc(1, sizeof *nova);
    if (!nova) {
        fprintf(stderr, "Sem memoria.\n");
        exit(1);
    }
    snprintf(nova->nome, TAM_NOME, "%s", nome);
    nova->tipo = tipo;
    equipeDisponibiliza(equipes, nova);

    if (equipes->fim)
        equipes->fim->prox = nova;
    else
        equipes->inicio = nova;
    equipes->fim = nova;
    return 1;
}

static Equipe *disponivelMaisAntiga(Equipes *equipes, TipoEquipe tipo) {
    Equipe *maisAntiga = NULL;
    for (Equipe *equipe = equipes->inicio; equipe; equipe = equipe->prox) {
        if (equipe->tipo == tipo && !equipe->chamado &&
            (!maisAntiga || equipe->ordemDisponivel < maisAntiga->ordemDisponivel))
            maisAntiga = equipe;
    }
    return maisAntiga;
}

Equipe *despacha(Equipes *equipes, Central *central) {
    for (int nivel = 0; nivel < NIVEIS; nivel++) {
        for (Chamado *chamado = central->fila[nivel].inicio; chamado;
             chamado = chamado->prox) {
            TipoEquipe tipoNecessario = chamado->tipo == FIO_CAIDO
                                            ? LINHA_VIVA : REDE;
            Equipe *equipe = disponivelMaisAntiga(equipes, tipoNecessario);

            if (!equipe) {
                continue;
            }

            centralRetira(central, chamado);
            chamado->status = EM_ATENDIMENTO;
            snprintf(chamado->equipe, TAM_NOME, "%s", equipe->nome);
            equipe->chamado = chamado;
            return equipe;
        }
    }
    return NULL;
}

void equipeImprime(const Equipe *equipe) {
    printf("%s (%s) - %s\n", equipe->nome, NOME_EQUIPE[equipe->tipo],
           equipe->chamado ? "em atendimento" : "disponivel");
    if (equipe->chamado)
        imprimeChamado(equipe->chamado);
}

void equipesLista(const Equipes *equipes) {
    for (Equipe *equipe = equipes->inicio; equipe; equipe = equipe->prox)
        equipeImprime(equipe);
}

void equipesDisponiveis(const Equipes *equipes) {
    for (Equipe *equipe = equipes->inicio; equipe; equipe = equipe->prox)
        if (!equipe->chamado)
            equipeImprime(equipe);
}

void equipesOcupadas(const Equipes *equipes) {
    for (Equipe *equipe = equipes->inicio; equipe; equipe = equipe->prox)
        if (equipe->chamado)
            equipeImprime(equipe);
}
