
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "protocole.h"
#include "saisie.h"

#define PORT_DATE 5001
#define PORT_LISTE 5002
#define PORT_CONTENU 5003
#define PORT_TEMPS 5004

int lire_complet(int socket, void *buffer, int taille)
{
    int total = 0;
    int n;

    while (total < taille) {
        n = read(socket, (char *)buffer + total, taille - total);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return n;

        total += n;
    }

    return total;
}

int ecrire_complet(int socket, const void *buffer, int taille)
{
    int total = 0;
    int n;

    while (total < taille) {
        n = write(socket, (const char *)buffer + total,
                  taille - total);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return n;

        total += n;
    }

    return total;
}

int connecter_serveur(int port)
{
    int sock;
    struct sockaddr_in adresse;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("Erreur socket");
        return -1;
    }

    memset(&adresse, 0, sizeof(adresse));
    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(port);

    if (inet_pton(AF_INET, "127.0.0.1",
                  &adresse.sin_addr) <= 0) {
        perror("Erreur adresse IP");
        close(sock);
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&adresse,
                sizeof(adresse)) < 0) {
        perror("Erreur connexion");
        close(sock);
        return -1;
    }

    return sock;
}

int authentifier(int sock, struct Identifiants *id)
{
    int resultat;

    if (!ecrire_complet(sock, id, sizeof(*id)))
        return 0;

    if (lire_complet(sock, &resultat, sizeof(int)) <= 0)
        return 0;

    return resultat;
}

int recevoir_reponse(int sock)
{
    int taille;
    char resultat[TAILLE_REPONSE + 1];

    if (lire_complet(sock, &taille, sizeof(int)) <= 0)
        return 0;

    if (taille < 0 || taille > TAILLE_REPONSE)
        return 0;

    if (lire_complet(sock, resultat, taille) <= 0 && taille > 0)
        return 0;

    resultat[taille] = '\0';

    printf("\n%s\n", resultat);
    return 1;
}

int main(void)
{
    int sockets[4] = {-1, -1, -1, -1};
    int ports[4] = {
        PORT_DATE, PORT_LISTE, PORT_CONTENU, PORT_TEMPS
    };

    int choix, i;
    char nom_fichier[TAILLE_NOM_FICHIER];
    struct Identifiants id;

    memset(&id, 0, sizeof(id));

    printf("====================================\n");
    printf("       CLIENT TCP MULTISERVEUR\n");
    printf("====================================\n");

  printf("Nom utilisateur : ");
scanf("%49s", id.utilisateur);

/* Consommer le retour a la ligne */
while (getchar() != '\n');

saisir_mot_de_passe(id.motdepasse, TAILLE_MOTDEPASSE);

    /* Connexion et authentification aux quatre serveurs */
    for (i = 0; i < 4; i++) {
        sockets[i] = connecter_serveur(ports[i]);

        if (sockets[i] < 0) {
            printf("Impossible de contacter le serveur sur le port %d.\n",
                   ports[i]);
            goto fin;
        }

        if (!authentifier(sockets[i], &id)) {
            printf("Authentification refusee par le serveur du port %d.\n",
                   ports[i]);
            goto fin;
        }
    }

    memset(&id, 0, sizeof(id));

    printf("\nAuthentification reussie.\n");

    do {
        printf("\n========== MENU ==========\n");
        printf("1. Date et heure\n");
        printf("2. Liste des fichiers\n");
        printf("3. Contenu d'un fichier\n");
        printf("4. Temps depuis la connexion\n");
        printf("0. Fin\n");
        printf("==========================\n");

        printf("Votre choix : ");

        if (scanf("%d", &choix) != 1) {
            printf("Saisie invalide.\n");
            goto fin;
        }

        if (choix < SERVICE_FIN || choix > SERVICE_TEMPS) {
            printf("Choix invalide.\n");
            continue;
        }

        if (choix == SERVICE_FIN)
            break;

        if (!ecrire_complet(sockets[choix - 1],
                            &choix, sizeof(int))) {
            printf("Erreur d'envoi de la demande.\n");
            goto fin;
        }

        if (choix == SERVICE_CONTENU) {
            memset(nom_fichier, 0, sizeof(nom_fichier));

            printf("Nom du fichier : ");

            if (scanf("%255s", nom_fichier) != 1)
                goto fin;

            if (!ecrire_complet(sockets[2], nom_fichier,
                                sizeof(nom_fichier))) {
                printf("Erreur d'envoi du nom du fichier.\n");
                goto fin;
            }
        }

        if (!recevoir_reponse(sockets[choix - 1])) {
            printf("Erreur de reception de la reponse.\n");
            goto fin;
        }

    } while (1);

fin:
    /* Informer chaque serveur de la fin de session */
    choix = SERVICE_FIN;

    for (i = 0; i < 4; i++) {
        if (sockets[i] >= 0) {
            ecrire_complet(sockets[i], &choix, sizeof(int));
            close(sockets[i]);
        }
    }

    memset(&id, 0, sizeof(id));

    printf("\nConnexion terminee.\n");
    return 0;
}
