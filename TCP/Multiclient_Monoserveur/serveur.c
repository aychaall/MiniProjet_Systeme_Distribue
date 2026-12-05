
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <dirent.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>

#include "protocole.h"
#include "authentification.h"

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
int envoyer_reponse(int client, const char *message)
{
    int taille = strlen(message);

    if (ecrire_complet(client, &taille, sizeof(int)) <= 0)
        return 0;

    if (ecrire_complet(client, message, taille) <= 0)
        return 0;

    return 1;
}

/* SERVICE 1 : Date et heure */
int service_date(int client)
{
    time_t maintenant;
    struct tm *date;
    char resultat[100];

    maintenant = time(NULL);
    date = localtime(&maintenant);

    if (date == NULL)
        return envoyer_reponse(client, "Erreur de date.");

    strftime(resultat, sizeof(resultat),
             "%d/%m/%Y %H:%M:%S", date);

    return envoyer_reponse(client, resultat);
}

/* SERVICE 2 : Liste des fichiers */
int service_liste(int client)
{
    DIR *repertoire;
    struct dirent *element;
    char resultat[TAILLE_REPONSE] = "";
    int longueur;

    repertoire = opendir(".");

    if (repertoire == NULL)
        return envoyer_reponse(client, "Impossible d'ouvrir le repertoire.");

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

    return envoyer_reponse(client, resultat);
}

/* SERVICE 3 : Contenu d'un fichier */
int service_contenu(int client)
{
    char nom_fichier[TAILLE_NOM_FICHIER];
    char resultat[TAILLE_REPONSE];

    FILE *fichier;
    size_t taille;

    memset(nom_fichier, 0, sizeof(nom_fichier));

    if (lire_complet(client, nom_fichier,
                     sizeof(nom_fichier)) <= 0)
        return 0;

    if (memchr(nom_fichier, '\0', sizeof(nom_fichier)) == NULL)
        return envoyer_reponse(client, "Nom de fichier invalide.");

    fichier = fopen(nom_fichier, "r");

    if (fichier == NULL)
        return envoyer_reponse(client, "Impossible d'ouvrir ce fichier.");

    taille = fread(resultat, 1, sizeof(resultat) - 1, fichier);
    resultat[taille] = '\0';

    if (ferror(fichier))
        strcpy(resultat, "Erreur pendant la lecture du fichier.");
    else if (taille == 0)
        strcpy(resultat, "Le fichier est vide.");

    fclose(fichier);

    return envoyer_reponse(client, resultat);
}

/* SERVICE 4 : Temps depuis la connexion */
int service_temps(int client, time_t debut)
{
    time_t maintenant = time(NULL);
    long secondes = (long)difftime(maintenant, debut);
    char resultat[100];

    snprintf(resultat, sizeof(resultat),
             "Temps ecoule depuis la connexion : %ld secondes.",
             secondes);

    return envoyer_reponse(client, resultat);
}

/* Traiter un client dans son processus fils */
void traiter_client(int client)
{
    struct Identifiants id;
    int resultat;
    int choix;
    time_t debut;

    /* Authentification */
    memset(&id, 0, sizeof(id));

    if (lire_complet(client, &id, sizeof(id)) <= 0)
        return;

    if (memchr(id.utilisateur, '\0', sizeof(id.utilisateur)) == NULL ||
        memchr(id.motdepasse, '\0', sizeof(id.motdepasse)) == NULL) {

        resultat = 0;

    } else {

        resultat = verifier_utilisateur(
            id.utilisateur,
            id.motdepasse
        );
    }

    memset(&id, 0, sizeof(id));

    if (ecrire_complet(client, &resultat, sizeof(int)) <= 0)
        return;

    if (!resultat) {
        printf("PID %d : authentification refusee.\n", getpid());
        return;
    }

    printf("PID %d : authentification reussie.\n", getpid());

    debut = time(NULL);

    /* Menu complet des services */
    while (1) {

        if (lire_complet(client, &choix, sizeof(int)) <= 0) {
            printf("PID %d : client deconnecte.\n", getpid());
            break;
        }

        switch (choix) {

            case SERVICE_DATE:
                if (!service_date(client))
                    return;
                break;

            case SERVICE_LISTE:
                if (!service_liste(client))
                    return;
                break;

            case SERVICE_CONTENU:
                if (!service_contenu(client))
                    return;
                break;

            case SERVICE_TEMPS:
                if (!service_temps(client, debut))
                    return;
                break;

            case SERVICE_FIN:
                printf("PID %d : fin de session.\n", getpid());
                return;

            default:
                if (!envoyer_reponse(client, "Choix invalide."))
                    return;
                break;
        }
    }
}

/* Programme principal */
int main(void)
{
    int serveur, client;
    struct sockaddr_in adresse;
    pid_t pid;

    serveur = socket(AF_INET, SOCK_STREAM, 0);

    if (serveur < 0) {
        perror("Erreur socket");
        return 1;
    }

    memset(&adresse, 0, sizeof(adresse));

    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(PORT);
    adresse.sin_addr.s_addr = INADDR_ANY;

    if (bind(serveur, (struct sockaddr *)&adresse,
             sizeof(adresse)) < 0) {

        perror("Erreur bind");
        close(serveur);
        return 1;
    }

    if (listen(serveur, 5) < 0) {
        perror("Erreur listen");
        close(serveur);
        return 1;
    }

    signal(SIGCHLD, SIG_IGN);

    printf("========================================\n");
    printf(" SERVEUR TCP MULTICLIENT MULTISERVICE\n");
    printf("========================================\n");

    while (1) {

        printf("\nEn attente d'un nouveau client...\n");

        client = accept(serveur, NULL, NULL);

        if (client < 0) {
            perror("Erreur accept");
            continue;
        }

        printf("Nouveau client connecte.\n");

        pid = fork();

        if (pid < 0) {

            perror("Erreur fork");
            close(client);

        } else if (pid == 0) {

            /* Processus fils */
            close(serveur);

            traiter_client(client);

            close(client);
            exit(0);

        } else {

            /* Processus pere */
            close(client);

            printf("Processus fils cree : PID %d\n", pid);
        }
    }

    close(serveur);

    return 0;
}
