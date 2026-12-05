
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <dirent.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "protocole.h"
#include "authentification.h"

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

void envoyer_reponse(int client, const char *message)
{
    int taille = strlen(message);

    if (ecrire_complet(client, &taille, sizeof(int)) > 0)
        ecrire_complet(client, message, taille);
}

/* Service 1 : Date et heure */
void service_date(int client)
{
    time_t maintenant = time(NULL);
    struct tm *date = localtime(&maintenant);
    char resultat[100];

    if (date == NULL) {
        envoyer_reponse(client, "Erreur de date.");
        return;
    }

    strftime(resultat, sizeof(resultat), "%d/%m/%Y %H:%M:%S", date);
    envoyer_reponse(client, resultat);
}

/* Service 2 : Liste des fichiers */
void service_liste(int client)
{
    DIR *repertoire = opendir(".");
    struct dirent *element;
    char resultat[TAILLE_REPONSE] = "";
    int longueur;

    if (repertoire == NULL) {
        envoyer_reponse(client, "Impossible d'ouvrir le repertoire.");
        return;
    }

    while ((element = readdir(repertoire)) != NULL) {
        longueur = strlen(resultat);

        if (longueur + strlen(element->d_name) + 2 < sizeof(resultat)) {
            strcat(resultat, element->d_name);
            strcat(resultat, "\n");
        }
    }

    closedir(repertoire);

    if (resultat[0] == '\0')
        strcpy(resultat, "Le repertoire est vide.");

    envoyer_reponse(client, resultat);
}

/* Service 3 : Lecture d'un fichier */
void service_contenu(int client)
{
    char nom_fichier[TAILLE_NOM_FICHIER] = {0};
    char resultat[TAILLE_REPONSE];

    if (lire_complet(client, nom_fichier, sizeof(nom_fichier)) <= 0)
        return;

    if (memchr(nom_fichier, '\0', sizeof(nom_fichier)) == NULL) {
        envoyer_reponse(client, "Nom de fichier invalide.");
        return;
    }

    FILE *fichier = fopen(nom_fichier, "r");

    if (fichier == NULL) {
        envoyer_reponse(client, "Impossible d'ouvrir ce fichier.");
        return;
    }

    size_t taille = fread(resultat, 1, sizeof(resultat) - 1, fichier);
    resultat[taille] = '\0';

    if (ferror(fichier))
        strcpy(resultat, "Erreur pendant la lecture du fichier.");
    else if (taille == 0)
        strcpy(resultat, "Le fichier est vide.");

    fclose(fichier);
    envoyer_reponse(client, resultat);
}

/* Service 4 : Temps depuis la connexion */
void service_temps(int client, time_t debut)
{
    char resultat[100];
    long secondes = (long)difftime(time(NULL), debut);

    snprintf(resultat, sizeof(resultat),
             "Temps ecoule depuis la connexion : %ld secondes.",
             secondes);

    envoyer_reponse(client, resultat);
}

int main(void)
{
    int serveur, client, choix, resultat;
    struct sockaddr_in adresse;
    struct Identifiants id;
    time_t debut;

    /* Creation et configuration du serveur */
    serveur = socket(AF_INET, SOCK_STREAM, 0);

    if (serveur < 0) {
        perror("Erreur socket");
        return 1;
    }

    int option = 1;
    setsockopt(serveur, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));

    memset(&adresse, 0, sizeof(adresse));
    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(PORT);
    adresse.sin_addr.s_addr = INADDR_ANY;

    if (bind(serveur, (struct sockaddr *)&adresse, sizeof(adresse)) < 0) {
        perror("Erreur bind");
        close(serveur);
        return 1;
    }

    if (listen(serveur, 5) < 0) {
        perror("Erreur listen");
        close(serveur);
        return 1;
    }

    printf("Serveur TCP demarre sur le port %d.\n", PORT);

    /* Accepter les clients successivement */
    while (1) {
        printf("\nEn attente d'un client...\n");

        client = accept(serveur, NULL, NULL);

        if (client < 0) {
            perror("Erreur accept");
            continue;
        }

        printf("Nouveau client connecte.\n");

        /* Authentification */
        memset(&id, 0, sizeof(id));

        if (lire_complet(client, &id, sizeof(id)) <= 0) {
            close(client);
            continue;
        }

        if (memchr(id.utilisateur, '\0', sizeof(id.utilisateur)) == NULL ||
            memchr(id.motdepasse, '\0', sizeof(id.motdepasse)) == NULL) {
            resultat = 0;
        } else {
            resultat = verifier_utilisateur(id.utilisateur, id.motdepasse);
        }

        memset(&id, 0, sizeof(id));

        if (ecrire_complet(client, &resultat, sizeof(int)) <= 0) {
            close(client);
            continue;
        }

        if (!resultat) {
            printf("Authentification refusee.\n");
            close(client);
            continue;
        }

        printf("Authentification reussie.\n");
        debut = time(NULL);

        /* Traitement des demandes */
        while (lire_complet(client, &choix, sizeof(int)) > 0) {
            switch (choix) {
                case SERVICE_DATE:
                    service_date(client);
                    break;

                case SERVICE_LISTE:
                    service_liste(client);
                    break;

                case SERVICE_CONTENU:
                    service_contenu(client);
                    break;

                case SERVICE_TEMPS:
                    service_temps(client, debut);
                    break;

                case SERVICE_FIN:
                    printf("Le client a termine sa session.\n");
                    goto fin_client;

                default:
                    envoyer_reponse(client, "Choix invalide.");
            }
        }

        printf("Client deconnecte.\n");

        fin_client:
        close(client);
        printf("Connexion fermee.\n");
    }

    close(serveur);
    return 0;
}
