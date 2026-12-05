
CC = gcc
CFLAGS = -Wall -Wextra -I../commun
LIBS = -lcrypto

COMMUN = ../commun
TEST = ../test

all: bin/client bin/serveur $(COMMUN)/creer_utilisateur

bin:
	mkdir -p bin

bin/client: client.c $(COMMUN)/saisie.c | bin
	$(CC) $(CFLAGS) client.c $(COMMUN)/saisie.c -o $@

bin/serveur: serveur.c $(COMMUN)/authentification.c | bin
	$(CC) $(CFLAGS) serveur.c $(COMMUN)/authentification.c -o $@ $(LIBS)

$(COMMUN)/creer_utilisateur: $(COMMUN)/creer_utilisateur.c $(COMMUN)/authentification.c $(COMMUN)/saisie.c
	$(CC) $(CFLAGS) $^ -o $@ $(LIBS)

bin/test: $(TEST)/test_multiclient_multiserveur.c $(TEST)/test_commun.h $(COMMUN)/saisie.c | bin
	$(CC) $(CFLAGS) $< $(COMMUN)/saisie.c -o $@

test: bin/test
	cd $(TEST) && ../Multiclient_Multiserveur/bin/test

clean:
	rm -f bin/client bin/serveur bin/test $(COMMUN)/creer_utilisateur

.PHONY: all test clean
