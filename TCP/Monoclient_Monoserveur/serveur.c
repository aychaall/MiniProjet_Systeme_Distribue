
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

#define TAILLE_REPONSE 65536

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

/* Envoyer une reponse au client */
void envoyer_reponse(int client, const char *message)
{
    int taille = strlen(message);

    if (ecrire_complet(client, &taille, sizeof(int)) <= 0)
        return;

    ecrire_complet(client, message, taille);
}

/* SERVICE 1 : Afficher la date et l'heure */
void service_date(int client)
{
    time_t maintenant;
    struct tm *date;
    char resultat[100];

    maintenant = time(NULL);
    date = localtime(&maintenant);

    if (date == NULL) {
        envoyer_reponse(client, "Erreur de date.");
        return;
    }

    strftime(resultat, sizeof(resultat),
             "%d/%m/%Y %H:%M:%S", date);

    envoyer_reponse(client, resultat);
}

/* SERVICE 2 : Lister les fichiers du repertoire */
void service_liste(int client)
{
    DIR *repertoire;
    struct dirent *element;
    char resultat[TAILLE_REPONSE] = "";
    int longueur;

    repertoire = opendir(".");

    if (repertoire == NULL) {
        envoyer_reponse(client, "Impossible d'ouvrir le repertoire.");
        return;
    }

    while ((element = readdir(repertoire)) != NULL) {

        longueur = strlen(resultat);

        if (longueur + strlen(element->d_name) + 2
            < sizeof(resultat)) {

            strcat(resultat, element->d_name);
            strcat(resultat, "\n");
        }
    }

    closedir(repertoire);

    if (resultat[0] == '\0')
        strcpy(resultat, "Le repertoire est vide.");

    envoyer_reponse(client, resultat);
}

/* SERVICE 3 : Afficher le contenu d'un fichier */
void service_contenu(int client)
{
    char nom_fichier[TAILLE_NOM_FICHIER];
    char resultat[TAILLE_REPONSE];

    FILE *fichier;
    size_t taille;

    memset(nom_fichier, 0, sizeof(nom_fichier));

    if (lire_complet(client, nom_fichier,
                     sizeof(nom_fichier)) <= 0)
        return;

    if (memchr(nom_fichier, '\0', sizeof(nom_fichier)) == NULL) {
        envoyer_reponse(client, "Nom de fichier invalide.");
        return;
    }

    fichier = fopen(nom_fichier, "r");

    if (fichier == NULL) {
        envoyer_reponse(client, "Impossible d'ouvrir ce fichier.");
        return;
    }

    taille = fread(resultat, 1, sizeof(resultat) - 1, fichier);
    resultat[taille] = '\0';

    if (ferror(fichier)) {
        strcpy(resultat, "Erreur pendant la lecture du fichier.");
    } else if (taille == 0) {
        strcpy(resultat, "Le fichier est vide.");
    }

    fclose(fichier);

    envoyer_reponse(client, resultat);
}

/* SERVICE 4 : Temps ecoule depuis la connexion */
void service_temps(int client, time_t debut)
{
    time_t maintenant;
    long secondes;
    char resultat[100];

    maintenant = time(NULL);
    secondes = (long)difftime(maintenant, debut);

    snprintf(resultat, sizeof(resultat),
             "Temps ecoule depuis la connexion : %ld secondes.",
             secondes);

    envoyer_reponse(client, resultat);
}

/* PROGRAMME PRINCIPAL */
int main(void)
{
    int serveur, client;
    int choix, resultat;

    struct sockaddr_in adresse;
    struct Identifiants id;

    time_t debut;

    /* Creation du socket */
    serveur = socket(AF_INET, SOCK_STREAM, 0);

    if (serveur < 0) {
        perror("Erreur socket");
        return 1;
    }

    /* Configuration de l'adresse */
    memset(&adresse, 0, sizeof(adresse));

    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(PORT);
    adresse.sin_addr.s_addr = INADDR_ANY;

    /* Association du socket a l'adresse */
    if (bind(serveur, (struct sockaddr *)&adresse,
             sizeof(adresse)) < 0) {

        perror("Erreur bind");
        close(serveur);
        return 1;
    }

    /* Mise en attente des connexions */
    if (listen(serveur, 5) < 0) {

        perror("Erreur listen");
        close(serveur);
        return 1;
    }

    printf("=================================\n");
    printf("      SERVEUR TCP DEMARRE\n");
    printf("=================================\n");

    /* Accepter les clients successivement */
    while (1) {

        printf("\nServeur en attente d'un client...\n");

        client = accept(serveur, NULL, NULL);

        if (client < 0) {
            perror("Erreur accept");
            continue;
        }

        printf("Nouveau client connecte.\n");

        /* ETAPE 1 : AUTHENTIFICATION */
        memset(&id, 0, sizeof(id));

        if (lire_complet(client, &id, sizeof(id)) <= 0) {

            printf("Erreur de reception des identifiants.\n");
            close(client);
            continue;
        }

        if (memchr(id.utilisateur, '\0',
                   sizeof(id.utilisateur)) == NULL ||
            memchr(id.motdepasse, '\0',
                   sizeof(id.motdepasse)) == NULL) {

            resultat = 0;

        } else {

            resultat = verifier_utilisateur(
                id.utilisateur,
                id.motdepasse
            );
        }

        /* Effacer les identifiants de la memoire */
        memset(&id, 0, sizeof(id));

        if (ecrire_complet(client, &resultat,
                           sizeof(int)) <= 0) {

            printf("Erreur d'envoi du resultat.\n");
            close(client);
            continue;
        }

        if (!resultat) {

            printf("Authentification refusee.\n");
            close(client);
            continue;
        }

        printf("Authentification reussie.\n");

        /* Memoriser l'heure de connexion */
        debut = time(NULL);

        /* ETAPE 2 : TRAITEMENT DES SERVICES */
        while (1) {

            if (lire_complet(client, &choix,
                             sizeof(int)) <= 0) {

                printf("Client deconnecte.\n");
                break;
            }

            switch (choix) {

                case SERVICE_DATE:
                    printf("Service date et heure demande.\n");
                    service_date(client);
                    break;

                case SERVICE_LISTE:
                    printf("Service liste des fichiers demande.\n");
                    service_liste(client);
                    break;

                case SERVICE_CONTENU:
                    printf("Service contenu d'un fichier demande.\n");
                    service_contenu(client);
                    break;

                case SERVICE_TEMPS:
                    printf("Service temps ecoule demande.\n");
                    service_temps(client, debut);
                    break;

                case SERVICE_FIN:
                    printf("Le client a termine sa session.\n");
                    goto fin_client;

                default:
                    printf("Choix invalide recu.\n");
                    envoyer_reponse(client, "Choix invalide.");
                    break;
            }
        }

fin_client:

        /* Fermer uniquement la connexion du client */
        close(client);

        printf("Connexion client fermee.\n");
    }

    /* Cette instruction ne sera atteinte que si la boucle est arretee */
    close(serveur);

    return 0;
}
