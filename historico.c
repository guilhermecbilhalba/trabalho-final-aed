#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "historico.h"

static void empilha(Chamado **topo, Chamado *chamado) {
    chamado->ant = NULL;
    chamado->prox = *topo;
    *topo = chamado;
}

static Chamado *desempilha(Chamado **topo) {
    Chamado *chamado = *topo;
    if (chamado) {
        *topo = chamado->prox;
        chamado->prox = NULL;
    }
    return chamado;
}

/* Inverte temporariamente a pilha para percorrer os chamados do mais antigo ao mais novo. */
static void preparaOrdemCronologica(Historico *h) {
    while (h->pilha)
        empilha(&h->auxiliar, desempilha(&h->pilha));
}

static void restauraHistorico(Historico *h) {
    while (h->auxiliar)
        empilha(&h->pilha, desempilha(&h->auxiliar));
}

void historicoInicia(Historico *h) {
    h->pilha = NULL;
    h->auxiliar = NULL;
    h->pagina = 1;
}

void historicoLibera(Historico *h) {
    Chamado *chamado;
    while ((chamado = desempilha(&h->pilha)) != NULL)
        free(chamado);
    while ((chamado = desempilha(&h->auxiliar)) != NULL)
        free(chamado);
    historicoInicia(h);
}

static void registra(Historico *h, Chamado *ch, Cadastro *cad, StatusChamado s) {
    Instalacao *i = instalacaoBusca(cad, ch->uc);
    if (i) {
        i->ativo = NULL;
        instalacaoReliga(i);
    }
    ch->status = s;
    empilha(&h->pilha, ch);
}

int encerraAtendimento(Historico *h, Equipes *e, Cadastro *cad, const char *nome) {
    Equipe *q = equipeBusca(e, nome);
    if (!q || !q->chamado)
        return 0;
    registra(h, q->chamado, cad, CONCLUIDO);
    equipeDisponibiliza(e, q);
    return 1;
}

int cancelaChamado(Historico *h, Central *c, Cadastro *cad, long uc) {
    Instalacao *i = instalacaoBusca(cad, uc);
    if (!i || !i->ativo)
        return 0;
    Chamado *ch = i->ativo;
    if (ch->status != ABERTO)
        return -1;
    centralRetira(c, ch);
    registra(h, ch, cad, CANCELADO);
    return 1;
}

void historicoMostra(Historico *h, int passo) {
    preparaOrdemCronologica(h);
    int total = 0;
    for (Chamado *ch = h->auxiliar; ch; ch = ch->prox)
        total++;

    int paginas = (total + POR_PAGINA - 1) / POR_PAGINA;
    if (paginas == 0) {
        puts("Historico vazio.");
        restauraHistorico(h);
        return;
    }

    if (passo == 0)
        h->pagina = 1;
    else
        h->pagina += passo;

    if (h->pagina < 1) {
        h->pagina = 1;
        puts("Primeira pagina.");
    } else if (h->pagina > paginas) {
        h->pagina = paginas;
        puts("Ultima pagina.");
    }

    printf("--- Pagina %d ---\n", h->pagina);
    int primeiro = (h->pagina - 1) * POR_PAGINA;
    int indice = 0;
    int exibidos = 0;
    while (h->auxiliar) {
        Chamado *ch = desempilha(&h->auxiliar);
        if (indice >= primeiro && exibidos < POR_PAGINA) {
            imprimeChamado(ch);
            exibidos++;
        }
        empilha(&h->pilha, ch);
        indice++;
    }
}

static int combina(const Chamado *chamado, Filtro filtro, const char *nome,
                   long valor) {
    switch (filtro) {
    case POR_EQUIPE: return strcmp(chamado->equipe, nome) == 0;
    case POR_UC:     return chamado->uc == valor;
    case CANCELADOS: return chamado->status == CANCELADO;
    case POR_TIPO:   return chamado->tipo == (TipoChamado)valor;
    }
    return 0;
}

void historicoConsulta(Historico *h, Filtro f, const char *nome, long valor) {
    preparaOrdemCronologica(h);
    size_t encontrados = 0;
    while (h->auxiliar) {
        Chamado *chamado = desempilha(&h->auxiliar);
        if (combina(chamado, f, nome, valor)) {
            imprimeChamado(chamado);
            encontrados++;
        }
        empilha(&h->pilha, chamado);
    }
    printf("Total: %zu\n", encontrados);
}
