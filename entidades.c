#include <stdio.h>
#include "entidades.h"

const char *NOME_INST[4] = {"residencial", "comercial", "industrial", "essencial"};
const char *NOME_CHAM[4] = {"fio", "poste", "transformador", "falta"};
const char *NOME_STATUS[4] = {"aberto", "em atendimento", "concluido", "cancelado"};
const char *NOME_EQUIPE[2] = {"viva", "rede"};

void imprimeChamado(const Chamado *chamado) {
    printf("  UC %ld | %s | urgencia %d | %s | equipe: %s\n",
           chamado->uc, NOME_CHAM[chamado->tipo], chamado->urgencia,
           NOME_STATUS[chamado->status],
           chamado->equipe[0] ? chamado->equipe : "-");
}
