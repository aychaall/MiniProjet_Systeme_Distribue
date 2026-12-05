
#ifndef TEST_COMMUN_H
#define TEST_COMMUN_H

#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "../commun/protocole.h"
#include "../commun/saisie.h"

#define ADRESSE_SERVEUR "127.0.0.1"
#define TAILLE_BUFFER 65536

static FILE *rapport;
static int reussis = 0;
static int echoues = 0;

/* Envoyer tous les octets */
static int envoyer(int sock, const void *donnees, size_t taille)
{
    const char *p = donnees;
    size_t total = 0;

    while (total < taille) {
        ssize_t n = write(sock, p + total, taille - total);

        if (n <= 0)
            return 0;

        total += (size_t)n;
    }

    return 1;
}

/* Recevoir tous les octets */
static int recevoir(int sock, void *donnees, size_t taille)
{
    char *p = donnees;
    size_t total = 0;

    while (total < taille) {
        ssize_t n = read(sock, p + total, taille - total);

        if (n <= 0)
            return 0;

        total += (size_t)n;
    }

    return 1;
}

/* Afficher et enregistrer un resultat */
static void afficher_resultat(const char *nom, int ok,
                              const char *detail)
{
    const char *etat = ok ? "REUSSI" : "ECHEC";

    printf("[%s] %s\n", etat, nom);

    fprintf(rapport, "[%s] %s\n", etat, nom);

    if (detail != NULL) {
        printf("       %s\n", detail);
        fprintf(rapport, "       %s\n", detail);
    }

    printf("\n");
    fprintf(rapport, "\n");

    fflush(rapport);

    if (ok)
        reussis++;
    else
        echoues++;
}

/* Ouvrir le rapport */
static int ouvrir_rapport(const char *fichier, const char *titre)
{
    rapport = fopen(fichier, "w");

    if (rapport == NULL) {
        perror("Erreur ouverture rapport");
        return 0;
    }

    printf("\n========================================\n");
    printf("       %s\n", titre);
    printf("========================================\n\n");

    fprintf(rapport, "========================================\n");
    fprintf(rapport, "       %s\n", titre);
    fprintf(rapport, "========================================\n\n");

    return 1;
}

/* Saisir les identifiants */
static int saisir_identifiants(char *nom, char *motdepasse)
{
    printf("Nom utilisateur : ");

    if (fgets(nom, TAILLE_UTILISATEUR, stdin) == NULL)
        return 0;

    nom[strcspn(nom, "\n")] = '\0';

    saisir_mot_de_passe(motdepasse, TAILLE_MOTDEPASSE);

    return 1;
}

/* Se connecter au serveur */
static int connecter(int port)
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
        return -1;

    struct sockaddr_in serveur;
    memset(&serveur, 0, sizeof(serveur));

    serveur.sin_family = AF_INET;
    serveur.sin_port = htons(port);

    if (inet_pton(AF_INET, ADRESSE_SERVEUR,
                  &serveur.sin_addr) <= 0) {
        close(sock);
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&serveur,
                sizeof(serveur)) < 0) {
        close(sock);
        return -1;
    }

    return sock;
}

/* Authentification */
static int authentifier(int sock, const char *nom,
                        const char *motdepasse)
{
    struct Identifiants id;
    memset(&id, 0, sizeof(id));

    snprintf(id.utilisateur, sizeof(id.utilisateur), "%s", nom);
    snprintf(id.motdepasse, sizeof(id.motdepasse), "%s", motdepasse);

    if (!envoyer(sock, &id, sizeof(id))) {
        memset(&id, 0, sizeof(id));
        return 0;
    }

    memset(&id, 0, sizeof(id));

    int reponse;

    if (!recevoir(sock, &reponse, sizeof(reponse)))
        return 0;

    return reponse == 1;
}

/* Tester un service */
static int tester_service(int sock, int service,
                          const char *fichier, char *reponse)
{
    int choix = service;

    if (!envoyer(sock, &choix, sizeof(choix)))
        return 0;

    if (service == SERVICE_CONTENU) {
        char nom[TAILLE_NOM_FICHIER] = {0};

        snprintf(nom, sizeof(nom), "%s", fichier);

        if (!envoyer(sock, nom, sizeof(nom)))
            return 0;
    }

    int taille;

    if (!recevoir(sock, &taille, sizeof(taille)))
        return 0;

    if (taille < 0 || taille >= TAILLE_BUFFER)
        return 0;

    if (!recevoir(sock, reponse, (size_t)taille))
        return 0;

    reponse[taille] = '\0';

    return 1;
}

/* Tester et enregistrer un service */
static void verifier_service(int sock, int service,
                             const char *nom,
                             const char *fichier,
                             const char *motif)
{
    char reponse[TAILLE_BUFFER] = {0};

    int ok = tester_service(sock, service, fichier, reponse);

    if (ok && motif != NULL)
        ok = strstr(reponse, motif) != NULL;

    afficher_resultat(nom, ok,
                      ok ? reponse :
                      "Erreur de communication ou resultat inattendu");
}

/* Fermer une connexion */
static void fermer_connexion(int sock)
{
    if (sock >= 0) {
        int fin = SERVICE_FIN;
        envoyer(sock, &fin, sizeof(fin));
        close(sock);
    }
}

/* Afficher le bilan */
static void terminer_tests(void)
{
    printf("\n========================================\n");
    printf("              RESULTATS\n");
    printf("========================================\n");
    printf("Tests reussis : %d\n", reussis);
    printf("Tests echoues : %d\n", echoues);

    fprintf(rapport, "========================================\n");
    fprintf(rapport, "              RESULTATS\n");
    fprintf(rapport, "========================================\n");
    fprintf(rapport, "Tests reussis : %d\n", reussis);
    fprintf(rapport, "Tests echoues : %d\n", echoues);

    fclose(rapport);
}

#endif
