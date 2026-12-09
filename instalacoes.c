#include <stdio.h>
#include <stdlib.h>
#include "instalacoes.h"

static int altura(const Instalacao *instalacao) {
    return instalacao ? instalacao->altura : 0;
}

static void atualizaAltura(Instalacao *instalacao) {
    int esquerda = altura(instalacao->esq);
    int direita = altura(instalacao->dir);
    instalacao->altura = 1 + (esquerda > direita ? esquerda : direita);
}

static Instalacao *rotacionaDireita(Instalacao *raiz) {
    Instalacao *novaRaiz = raiz->esq;
    raiz->esq = novaRaiz->dir;
    novaRaiz->dir = raiz;
    atualizaAltura(raiz);
    atualizaAltura(novaRaiz);
    return novaRaiz;
}

static Instalacao *rotacionaEsquerda(Instalacao *raiz) {
    Instalacao *novaRaiz = raiz->dir;
    raiz->dir = novaRaiz->esq;
    novaRaiz->esq = raiz;
    atualizaAltura(raiz);
    atualizaAltura(novaRaiz);
    return novaRaiz;
}

static Instalacao *balanceia(Instalacao *raiz) {
    atualizaAltura(raiz);
    int fator = altura(raiz->esq) - altura(raiz->dir);
    if (fator > 1) {
        if (altura(raiz->esq->dir) > altura(raiz->esq->esq))
            raiz->esq = rotacionaEsquerda(raiz->esq);
        return rotacionaDireita(raiz);
    }
    if (fator < -1) {
        if (altura(raiz->dir->esq) > altura(raiz->dir->dir))
            raiz->dir = rotacionaDireita(raiz->dir);
        return rotacionaEsquerda(raiz);
    }
    return raiz;
}

static Instalacao *insereNaArvore(Instalacao *raiz, Instalacao *nova) {
    if (!raiz)
        return nova;
    if (nova->uc < raiz->uc)
        raiz->esq = insereNaArvore(raiz->esq, nova);
    else
        raiz->dir = insereNaArvore(raiz->dir, nova);
    return balanceia(raiz);
}

static Instalacao *removeMenor(Instalacao *raiz, Instalacao **menor) {
    if (!raiz->esq) {
        *menor = raiz;
        return raiz->dir;
    }
    raiz->esq = removeMenor(raiz->esq, menor);
    return balanceia(raiz);
}

static Instalacao *removeDaArvore(Instalacao *raiz, long uc,
                                  Instalacao **removida) {
    if (!raiz)
        return NULL;
    if (uc < raiz->uc) {
        raiz->esq = removeDaArvore(raiz->esq, uc, removida);
    } else if (uc > raiz->uc) {
        raiz->dir = removeDaArvore(raiz->dir, uc, removida);
    } else {
        *removida = raiz;
        if (!raiz->esq)
            return raiz->dir;
        if (!raiz->dir)
            return raiz->esq;

        Instalacao *sucessora = NULL;
        Instalacao *direita = removeMenor(raiz->dir, &sucessora);
        sucessora->esq = raiz->esq;
        sucessora->dir = direita;
        raiz = sucessora;
    }
    return balanceia(raiz);
}

static void liberaArvore(Instalacao *raiz) {
    if (!raiz)
        return;
    liberaArvore(raiz->esq);
    liberaArvore(raiz->dir);
    free(raiz);
}

void cadastroInicia(Cadastro *cadastro) {
    cadastro->raiz = NULL;
}

void cadastroLibera(Cadastro *cadastro) {
    liberaArvore(cadastro->raiz);
    cadastro->raiz = NULL;
}

Instalacao *instalacaoBusca(const Cadastro *cadastro, long uc) {
    Instalacao *atual = cadastro->raiz;
    while (atual) {
        if (uc == atual->uc)
            return atual;
        atual = uc < atual->uc ? atual->esq : atual->dir;
    }
    return NULL;
}

int instalacaoInsere(Cadastro *cadastro, long uc, TipoInstalacao tipo,
                     const char *titular) {
    if (instalacaoBusca(cadastro, uc))
        return 0;

    Instalacao *nova = calloc(1, sizeof *nova);
    if (!nova) {
        fprintf(stderr, "Sem memoria.\n");
        exit(1);
    }
    nova->uc = uc;
    nova->tipo = tipo;
    nova->altura = 1;
    snprintf(nova->titular, TAM_NOME, "%s", titular);
    cadastro->raiz = insereNaArvore(cadastro->raiz, nova);
    return 1;
}

int instalacaoRemove(Cadastro *cadastro, long uc) {
    Instalacao *instalacao = instalacaoBusca(cadastro, uc);
    if (!instalacao)
        return 0;
    if (instalacao->ativo)
        return -1;

    Instalacao *removida = NULL;
    cadastro->raiz = removeDaArvore(cadastro->raiz, uc, &removida);
    free(removida);
    return 1;
}

void instalacaoDesliga(Instalacao *instalacao) {
    instalacao->semEnergia = 1;
}

void instalacaoReliga(Instalacao *instalacao) {
    instalacao->semEnergia = 0;
}

void instalacaoImprime(const Instalacao *instalacao) {
    printf("  UC %ld | %s | %s | %s energia\n", instalacao->uc,
           instalacao->titular, NOME_INST[instalacao->tipo],
           instalacao->semEnergia ? "SEM" : "com");
}

static void percorreSemEnergia(const Instalacao *raiz, size_t *quantidade) {
    if (!raiz)
        return;
    percorreSemEnergia(raiz->esq, quantidade);
    if (raiz->semEnergia) {
        instalacaoImprime(raiz);
        (*quantidade)++;
    }
    percorreSemEnergia(raiz->dir, quantidade);
}

void listaSemEnergia(const Cadastro *cadastro) {
    size_t quantidade = 0;
    percorreSemEnergia(cadastro->raiz, &quantidade);
    printf("Total sem energia: %zu\n", quantidade);
}

static void percorrePorTipo(const Instalacao *raiz, TipoInstalacao tipo,
                            size_t *quantidade) {
    if (!raiz)
        return;
    percorrePorTipo(raiz->esq, tipo, quantidade);
    if (raiz->tipo == tipo) {
        instalacaoImprime(raiz);
        (*quantidade)++;
    }
    percorrePorTipo(raiz->dir, tipo, quantidade);
}

void listaPorTipo(const Cadastro *cadastro, TipoInstalacao tipo) {
    size_t quantidade = 0;
    percorrePorTipo(cadastro->raiz, tipo, &quantidade);
    printf("Total: %zu\n", quantidade);
}
