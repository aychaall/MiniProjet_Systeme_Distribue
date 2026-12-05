
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "protocole.h"
#include "saisie.h"

int lire_complet(int socket, void *buffer, int taille)
{
    int total = 0, n;

    while (total < taille) {
        n = read(socket, (char *)buffer + total, taille - total);
        if (n <= 0) return n;
        total += n;
    }

    return total;
}

int ecrire_complet(int socket, const void *buffer, int taille)
{
    int total = 0, n;

    while (total < taille) {
        n = write(socket, (const char *)buffer + total, taille - total);
        if (n <= 0) return n;
        total += n;
    }

    return total;
}

int recevoir_reponse(int serveur)
{
    int taille;
    char reponse[TAILLE_REPONSE + 1];

    if (lire_complet(serveur, &taille, sizeof(int)) <= 0 ||
        taille < 0 || taille > TAILLE_REPONSE) {
        printf("Erreur de reception de la reponse.\n");
        return 0;
    }

    if (lire_complet(serveur, reponse, taille) <= 0)
        return 0;

    reponse[taille] = '\0';
    printf("\n%s\n", reponse);

    return 1;
}

int main(void)
{
    int serveur, choix, resultat;
    char ligne[20];
    char nom_fichier[TAILLE_NOM_FICHIER];

    struct sockaddr_in adresse;
    struct Identifiants id;

    /* Connexion au serveur */
    serveur = socket(AF_INET, SOCK_STREAM, 0);

    if (serveur < 0) {
        perror("Erreur socket");
        return 1;
    }

    memset(&adresse, 0, sizeof(adresse));
    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &adresse.sin_addr);

    if (connect(serveur, (struct sockaddr *)&adresse, sizeof(adresse)) < 0) {
        perror("Erreur connexion");
        close(serveur);
        return 1;
    }

    printf("Connexion au serveur reussie.\n");

    /* Authentification */
    memset(&id, 0, sizeof(id));

    printf("\nNom d'utilisateur : ");
    fgets(id.utilisateur, sizeof(id.utilisateur), stdin);
    id.utilisateur[strcspn(id.utilisateur, "\n")] = '\0';

    saisir_mot_de_passe(id.motdepasse, sizeof(id.motdepasse));

    if (ecrire_complet(serveur, &id, sizeof(id)) <= 0) {
        printf("Erreur d'envoi des identifiants.\n");
        memset(&id, 0, sizeof(id));
        close(serveur);
        return 1;
    }

    memset(&id, 0, sizeof(id));

    if (lire_complet(serveur, &resultat, sizeof(int)) <= 0 || !resultat) {
        printf("Authentification refusee.\n");
        close(serveur);
        return 1;
    }

    printf("\nAuthentification reussie.\n");

    /* Menu des services */
    while (1) {
        printf("\n========== MENU ==========\n");
        printf("1. Date et heure\n");
        printf("2. Liste des fichiers\n");
        printf("3. Lire un fichier\n");
        printf("4. Temps depuis la connexion\n");
        printf("0. Quitter\n");
        printf("==========================\n");
        printf("Votre choix : ");

        if (fgets(ligne, sizeof(ligne), stdin) == NULL)
            break;

        if (sscanf(ligne, "%d", &choix) != 1) {
            printf("Veuillez saisir un nombre.\n");
            continue;
        }

        if (ecrire_complet(serveur, &choix, sizeof(int)) <= 0)
            break;

        if (choix == SERVICE_FIN) {
            printf("Deconnexion...\n");
            break;
        }

        if (choix < SERVICE_DATE || choix > SERVICE_TEMPS) {
            printf("Choix invalide.\n");
            continue;
        }

        if (choix == SERVICE_CONTENU) {
            memset(nom_fichier, 0, sizeof(nom_fichier));

            printf("Nom du fichier : ");
            if (fgets(nom_fichier, sizeof(nom_fichier), stdin) == NULL)
                break;

            nom_fichier[strcspn(nom_fichier, "\n")] = '\0';

            if (ecrire_complet(serveur, nom_fichier,
                               sizeof(nom_fichier)) <= 0)
                break;
        }

        if (!recevoir_reponse(serveur)) {
            printf("Connexion interrompue.\n");
            break;
        }
    }

    close(serveur);
    printf("Client deconnecte.\n");

    return 0;
}
