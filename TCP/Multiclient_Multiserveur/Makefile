
CC = gcc
CFLAGS = -Wall -Wextra -I../commun
LIBS = -lcrypto

COMMUN = ../commun

all: bin/client bin/serveur

bin:
	mkdir -p bin

bin/client: client.c $(COMMUN)/saisie.c $(COMMUN)/protocole.h | bin
	$(CC) $(CFLAGS) client.c $(COMMUN)/saisie.c -o bin/client

bin/serveur: serveur.c $(COMMUN)/authentification.c $(COMMUN)/protocole.h | bin
	$(CC) $(CFLAGS) serveur.c $(COMMUN)/authentification.c -o bin/serveur $(LIBS)

utilisateur:
	$(CC) $(CFLAGS) $(COMMUN)/creer_utilisateur.c $(COMMUN)/authentification.c $(COMMUN)/saisie.c -o $(COMMUN)/creer_utilisateur $(LIBS)

clean:
	rm -f bin/client bin/serveur

clean-utilisateur:
	rm -f $(COMMUN)/creer_utilisateur

.PHONY: all bin utilisateur clean clean-utilisateur
