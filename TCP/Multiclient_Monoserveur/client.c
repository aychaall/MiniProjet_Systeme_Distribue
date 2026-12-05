
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "protocole.h"
#include "saisie.h"

/* Lire exactement le nombre d'octets demande */
int lire_complet(int socket, void *buffer, int taille)
{
    int total = 0;
    int n;

    while (total < taille) {

        n = read(socket, (char *)buffer + total, taille - total);

        if (n <= 0)
            return n;

        total += n;
    }

    return total;
}

/* Envoyer exactement le nombre d'octets demande */
int ecrire_complet(int socket, const void *buffer, int taille)
{
    int total = 0;
    int n;

    while (total < taille) {

        n = write(socket, (const char *)buffer + total,
                  taille - total);

        if (n <= 0)
            return n;

        total += n;
    }

    return total;
}

/* Recevoir et afficher la reponse du serveur */
int recevoir_reponse(int serveur)
{
    int taille;
    char reponse[TAILLE_REPONSE + 1];

    if (lire_complet(serveur, &taille, sizeof(int)) <= 0) {
        printf("Erreur de reception de la taille.\n");
        return 0;
    }

    if (taille < 0 || taille > TAILLE_REPONSE) {
        printf("Taille de reponse invalide.\n");
        return 0;
    }

    if (lire_complet(serveur, reponse, taille) <= 0) {
        printf("Erreur de reception de la reponse.\n");
        return 0;
    }

    reponse[taille] = '\0';

    printf("\n========== REPONSE DU SERVEUR ==========\n");
    printf("%s\n", reponse);
    printf("========================================\n");

    return 1;
}

int main(void)
{
    int serveur;
    int resultat;
    int choix;

    char ligne[20];
    char nom_fichier[TAILLE_NOM_FICHIER];

    struct sockaddr_in adresse;
    struct Identifiants id;

    /* 1. Creation du socket */
    serveur = socket(AF_INET, SOCK_STREAM, 0);

    if (serveur < 0) {
        perror("Erreur socket");
        return 1;
    }

    /* 2. Configuration de l'adresse */
    memset(&adresse, 0, sizeof(adresse));

    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1",
                  &adresse.sin_addr) <= 0) {

        printf("Adresse IP invalide.\n");
        close(serveur);
        return 1;
    }

    /* 3. Connexion au serveur */
    if (connect(serveur, (struct sockaddr *)&adresse,
                sizeof(adresse)) < 0) {

        perror("Erreur connect");
        close(serveur);
        return 1;
    }

    printf("========================================\n");
    printf("       CLIENT TCP CONNECTE\n");
    printf("========================================\n");

    /* 4. Authentification */
    memset(&id, 0, sizeof(id));

    printf("\nNom d'utilisateur : ");

    if (fgets(id.utilisateur,
              sizeof(id.utilisateur), stdin) == NULL) {

        close(serveur);
        return 1;
    }

    id.utilisateur[strcspn(id.utilisateur, "\n")] = '\0';

    saisir_mot_de_passe(id.motdepasse,
                        sizeof(id.motdepasse));

    /* Envoyer les identifiants */
    if (ecrire_complet(serveur, &id, sizeof(id)) <= 0) {

        printf("Erreur d'envoi des identifiants.\n");

        memset(&id, 0, sizeof(id));
        close(serveur);

        return 1;
    }

    /* Effacer les identifiants de la memoire */
    memset(&id, 0, sizeof(id));

    /* Recevoir le resultat de l'authentification */
    if (lire_complet(serveur, &resultat, sizeof(int)) <= 0) {

        printf("Erreur de reception du resultat.\n");
        close(serveur);

        return 1;
    }

    if (!resultat) {

        printf("\nAuthentification refusee.\n");
        close(serveur);

        return 0;
    }

    printf("\nAuthentification reussie.\n");

    /* 5. Menu des services */
    while (1) {

        printf("\n============== MENU ==============\n");
        printf("1. Afficher la date et l'heure\n");
        printf("2. Lister les fichiers du repertoire\n");
        printf("3. Afficher le contenu d'un fichier\n");
        printf("4. Afficher le temps depuis la connexion\n");
        printf("0. Fin\n");
        printf("==================================\n");

        printf("Votre choix : ");

        if (fgets(ligne, sizeof(ligne), stdin) == NULL)
            break;

        if (sscanf(ligne, "%d", &choix) != 1) {

            printf("Veuillez saisir un nombre valide.\n");
            continue;
        }

        /* Envoyer le choix au serveur */
        if (ecrire_complet(serveur, &choix, sizeof(int)) <= 0) {

            printf("Erreur d'envoi du choix.\n");
            break;
        }

        /* Fin de session */
        if (choix == SERVICE_FIN) {

            printf("\nDeconnexion du serveur...\n");
            break;
        }

        /* Service 3 : demander le nom du fichier */
        if (choix == SERVICE_CONTENU) {

            memset(nom_fichier, 0, sizeof(nom_fichier));

            printf("Nom du fichier : ");

            if (fgets(nom_fichier,
                      sizeof(nom_fichier), stdin) == NULL)
                break;

            nom_fichier[strcspn(nom_fichier, "\n")] = '\0';

            if (ecrire_complet(serveur, nom_fichier,
                               sizeof(nom_fichier)) <= 0) {

                printf("Erreur d'envoi du nom du fichier.\n");
                break;
            }
        }

        /* Recevoir le resultat du service */
        if (!recevoir_reponse(serveur)) {

            printf("Connexion interrompue.\n");
            break;
        }
    }

    /* 6. Fermeture de la connexion */
    close(serveur);

    printf("Client deconnecte.\n");

    return 0;
}
