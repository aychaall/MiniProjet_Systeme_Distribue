
CC = gcc
CFLAGS = -Wall -Wextra -I../commun

all: test_monoclient_monoserveur \
     test_multiclient_monoserveur \
     test_multiclient_multiserveur

test_monoclient_monoserveur: test_monoclient_monoserveur.c test_commun.h
	$(CC) $(CFLAGS) test_monoclient_monoserveur.c ../commun/saisie.c -o test_monoclient_monoserveur

test_multiclient_monoserveur: test_multiclient_monoserveur.c test_commun.h
	$(CC) $(CFLAGS) test_multiclient_monoserveur.c ../commun/saisie.c -o test_multiclient_monoserveur

test_multiclient_multiserveur: test_multiclient_multiserveur.c test_commun.h
	$(CC) $(CFLAGS) test_multiclient_multiserveur.c ../commun/saisie.c -o test_multiclient_multiserveur

clean:
	rm -f test_monoclient_monoserveur
	rm -f test_multiclient_monoserveur
	rm -f test_multiclient_multiserveur

.PHONY: all clean
