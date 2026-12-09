CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
OBJ = main.o entidades.o instalacoes.o chamados.o equipes.o historico.o

all: central gerador

central: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

gerador: gerador.c
	$(CC) $(CFLAGS) -o $@ gerador.c

%.o: %.c *.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o central gerador dados.txt
