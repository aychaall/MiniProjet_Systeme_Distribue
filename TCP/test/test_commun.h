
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

static int envoyer(int sock, const void *data, size_t taille)
{
    const char *p = data;
    size_t total = 0;

    while (total < taille) {
        ssize_t n = write(sock, p + total, taille - total);
        if (n <= 0) return 0;
        total += n;
    }

    return 1;
}

static int recevoir(int sock, void *data, size_t taille)
{
    char *p = data;
    size_t total = 0;

    while (total < taille) {
        ssize_t n = read(sock, p + total, taille - total);
        if (n <= 0) return 0;
        total += n;
    }

    return 1;
}

static int ouvrir_rapport(const char *fichier, const char *titre)
{
    rapport = fopen(fichier, "w");

    if (!rapport) {
        perror("Erreur rapport");
        return 0;
    }

    printf("\n========================================\n");
    printf("       %s\n", titre);
    printf("========================================\n\n");

    fprintf(rapport, "%s\n\n", titre);

    return 1;
}

static int saisir_identifiants(char *nom, char *pass)
{
    printf("Nom utilisateur : ");

    if (!fgets(nom, TAILLE_UTILISATEUR, stdin))
        return 0;

    nom[strcspn(nom, "\n")] = '\0';

    saisir_mot_de_passe(pass, TAILLE_MOTDEPASSE);

    return 1;
}

static int connecter(int port)
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        printf("[ERREUR] Creation du socket impossible.\n");
        fflush(stdout);
        return -1;
    }

    struct sockaddr_in serveur = {0};

    serveur.sin_family = AF_INET;
    serveur.sin_port = htons(port);

    if (inet_pton(AF_INET, ADRESSE_SERVEUR,
                  &serveur.sin_addr) <= 0) {
        printf("[ERREUR] Adresse serveur invalide.\n");
        close(sock);
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&serveur,
                sizeof(serveur)) < 0) {
        printf("[ERREUR] Connexion impossible au port %d.\n", port);
        fflush(stdout);
        close(sock);
        return -1;
    }

    return sock;
}

static int authentifier(int sock, const char *nom, const char *pass)
{
    struct Identifiants id = {0};
    int reponse;

    snprintf(id.utilisateur, sizeof(id.utilisateur), "%s", nom);
    snprintf(id.motdepasse, sizeof(id.motdepasse), "%s", pass);

    if (!envoyer(sock, &id, sizeof(id))) {
        printf("[ERREUR] Envoi des identifiants impossible.\n");
        return 0;
    }

    memset(&id, 0, sizeof(id));

    if (!recevoir(sock, &reponse, sizeof(reponse))) {
        printf("[ERREUR] Pas de reponse pour l'authentification.\n");
        return 0;
    }

    if (reponse != 1) {
        printf("[ERREUR] Identifiants incorrects.\n");
        return 0;
    }

    return 1;
}

static int tester_service(int sock, int service,
                          const char *fichier, char *reponse)
{
    int taille;

    if (!envoyer(sock, &service, sizeof(service))) {
        printf("[ERREUR] Envoi de la demande impossible.\n");
        return 0;
    }

    if (service == SERVICE_CONTENU) {
        char nom[TAILLE_NOM_FICHIER] = {0};

        if (!fichier) {
            printf("[ERREUR] Nom de fichier manquant.\n");
            return 0;
        }

        snprintf(nom, sizeof(nom), "%s", fichier);

        if (!envoyer(sock, nom, sizeof(nom))) {
            printf("[ERREUR] Envoi du nom de fichier impossible.\n");
            return 0;
        }
    }

    if (!recevoir(sock, &taille, sizeof(taille))) {
        printf("[ERREUR] Le serveur n'a pas repondu au service.\n");
        return 0;
    }

    if (taille < 0 || taille >= TAILLE_BUFFER) {
        printf("[ERREUR] Taille de reponse invalide.\n");
        return 0;
    }

    if (!recevoir(sock, reponse, (size_t)taille)) {
        printf("[ERREUR] Reception des donnees impossible.\n");
        return 0;
    }

    reponse[taille] = '\0';

    return 1;
}

static void verifier_service(int sock, int service,
                             const char *nom, const char *fichier,
                             const char *motif)
{
    char reponse[TAILLE_BUFFER] = {0};

    int ok = tester_service(sock, service, fichier, reponse);

    if (ok && motif)
        ok = strstr(reponse, motif) != NULL;

    printf("[%s] %s\n", ok ? "REUSSI" : "ECHEC", nom);

    if (ok)
        printf("       %s\n", reponse);

    fflush(stdout);

    if (ok)
        reussis++;
    else
        echoues++;
}

static void afficher_resultat(const char *nom, int ok,
                              const char *detail)
{
    printf("[%s] %s\n", ok ? "REUSSI" : "ECHEC", nom);

    fprintf(rapport, "[%s] %s\n",
            ok ? "REUSSI" : "ECHEC", nom);

    if (detail) {
        printf("       %s\n", detail);
        fprintf(rapport, "       %s\n", detail);
    }

    printf("\n");
    fprintf(rapport, "\n");

    fflush(stdout);
    fflush(rapport);

    if (ok)
        reussis++;
    else
        echoues++;
}

static void fermer_connexion(int sock)
{
    if (sock >= 0) {
        int fin = SERVICE_FIN;
        envoyer(sock, &fin, sizeof(fin));
        close(sock);
    }
}

static void terminer_tests(void)
{
    printf("\n========================================\n");
    printf("              RESULTATS\n");
    printf("========================================\n");
    printf("Tests reussis : %d\n", reussis);
    printf("Tests echoues : %d\n", echoues);

    fprintf(rapport, "\n========================================\n");
    fprintf(rapport, "Tests reussis : %d\n", reussis);
    fprintf(rapport, "Tests echoues : %d\n", echoues);

    fclose(rapport);
}

#endif
