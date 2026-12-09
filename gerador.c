#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    long totalInstalacoes = argc > 1 ? atol(argv[1]) : 1000;
    long totalChamados = argc > 2 ? atol(argv[2]) : 100;
    const char *tiposInstalacao[] = {
        "residencial", "comercial", "industrial", "essencial"
    };
    const char *tiposChamado[] = {"fio", "poste", "transformador", "falta"};

    if (totalInstalacoes < 1)
        totalInstalacoes = 1;
    srand(42);
    for (long uc = 1; uc <= totalInstalacoes; uc++) {
        puts("1\n1");
        printf("%ld\n%s\nTitular Ficticio %ld\n", uc,
               tiposInstalacao[rand() % 4], uc);
    }

    for (int numeroEquipe = 1; numeroEquipe <= 10; numeroEquipe++) {
        puts("2\n1");
        printf("%s\nEquipe %02d\n", numeroEquipe <= 3 ? "viva" : "rede",
               numeroEquipe);
    }

    for (long numeroChamado = 0; numeroChamado < totalChamados; numeroChamado++) {
        puts("3\n1");
        printf("%ld\n%s\n", rand() % totalInstalacoes + 1,
               tiposChamado[rand() % 4]);
    }
    puts("0");
    return 0;
}
