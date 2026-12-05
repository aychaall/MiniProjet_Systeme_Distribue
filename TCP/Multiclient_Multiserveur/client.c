
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "protocole.h"
#include "saisie.h"

#define NB_SERVEURS 4

int ports[] = {5001, 5002, 5003, 5004};

int lire_complet(int sock, void *buffer, int taille)
{
    int total = 0, n;

    while (total < taille) {
        n = read(sock, (char *)buffer + total, taille - total);

        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return n;

        total += n;
    }

    return total;
}

int ecrire_complet(int sock, const void *buffer, int taille)
{
    int total = 0, n;

    while (total < taille) {
        n = write(sock, (const char *)buffer + total, taille - total);

        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return n;

        total += n;
    }

    return total;
}

int connecter(int port)
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in adresse = {0};

    if (sock < 0)
        return -1;

    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &adresse.sin_addr);

    if (connect(sock, (struct sockaddr *)&adresse, sizeof(adresse)) < 0) {
        close(sock);
        return -1;
    }

    return sock;
}

int authentifier(int sock, struct Identifiants *id)
{
    int resultat;

    if (ecrire_complet(sock, id, sizeof(*id)) <= 0)
        return 0;

    if (lire_complet(sock, &resultat, sizeof(int)) <= 0)
        return 0;

    return resultat;
}

int recevoir_reponse(int sock)
{
    int taille;
    char resultat[TAILLE_REPONSE + 1];

    if (lire_complet(sock, &taille, sizeof(int)) <= 0 ||
        taille < 0 || taille > TAILLE_REPONSE)
        return 0;

    if (taille > 0 && lire_complet(sock, resultat, taille) <= 0)
        return 0;

    resultat[taille] = '\0';
    printf("\n%s\n", resultat);

    return 1;
}

int main(void)
{
    int sockets[NB_SERVEURS] = {-1, -1, -1, -1};
    int actifs[NB_SERVEURS] = {0};
    int choix, i;

    char ligne[20];
    char nom_fichier[TAILLE_NOM_FICHIER];
    struct Identifiants id = {0};

    printf("===== CLIENT TCP MULTISERVEUR =====\n");

    /* Authentification */
    printf("Nom utilisateur : ");
    if (fgets(id.utilisateur, sizeof(id.utilisateur), stdin) == NULL)
        return 1;

    id.utilisateur[strcspn(id.utilisateur, "\n")] = '\0';

    saisir_mot_de_passe(id.motdepasse, sizeof(id.motdepasse));

    /* Connexion aux quatre serveurs */
    for (i = 0; i < NB_SERVEURS; i++) {
        sockets[i] = connecter(ports[i]);

        if (sockets[i] < 0) {
            printf("Connexion impossible au port %d.\n", ports[i]);
            goto fin;
        }

        if (!authentifier(sockets[i], &id)) {
            printf("Authentification refusee sur le port %d.\n", ports[i]);
            goto fin;
        }

        actifs[i] = 1;
        printf("Serveur %d : connecte et authentifie.\n", ports[i]);
    }

    memset(&id, 0, sizeof(id));
    printf("\nAuthentification reussie.\n");

    /* Menu */
    while (1) {
        printf("\n========== MENU ==========\n");
        printf("1. Date et heure\n");
        printf("2. Liste des fichiers\n");
        printf("3. Lire un fichier\n");
        printf("4. Temps depuis connexion\n");
        printf("0. Quitter\n");
        printf("Votre choix : ");

        if (fgets(ligne, sizeof(ligne), stdin) == NULL)
            break;

        if (sscanf(ligne, "%d", &choix) != 1) {
            printf("Saisie invalide.\n");
            continue;
        }

        if (choix == SERVICE_FIN)
            break;

        if (choix < SERVICE_DATE || choix > SERVICE_TEMPS) {
            printf("Choix invalide.\n");
            continue;
        }

        /* Envoyer la demande au serveur correspondant */
        if (ecrire_complet(sockets[choix - 1], &choix, sizeof(int)) <= 0)
            break;

        if (choix == SERVICE_CONTENU) {
            memset(nom_fichier, 0, sizeof(nom_fichier));

            printf("Nom du fichier : ");
            if (fgets(nom_fichier, sizeof(nom_fichier), stdin) == NULL)
                break;

            nom_fichier[strcspn(nom_fichier, "\n")] = '\0';

            if (ecrire_complet(sockets[2], nom_fichier,
                               sizeof(nom_fichier)) <= 0)
                break;
        }

        if (!recevoir_reponse(sockets[choix - 1])) {
            printf("Erreur de reception.\n");
            break;
        }
    }

fin:
    /* Fermer les connexions */
    choix = SERVICE_FIN;

    for (i = 0; i < NB_SERVEURS; i++) {
        if (sockets[i] >= 0) {
            if (actifs[i])
                ecrire_complet(sockets[i], &choix, sizeof(int));

            close(sockets[i]);
        }
    }

    memset(&id, 0, sizeof(id));
    printf("\nClient deconnecte.\n");

    return 0;
}
