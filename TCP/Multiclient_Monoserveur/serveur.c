
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <dirent.h>
#include <signal.h>
#include <sys/types.h>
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

int envoyer_reponse(int client, const char *message)
{
    int taille = strlen(message);

    return ecrire_complet(client, &taille, sizeof(int)) > 0 &&
           ecrire_complet(client, message, taille) > 0;
}

/* Service 1 : Date et heure */
int service_date(int client)
{
    time_t maintenant = time(NULL);
    struct tm *date = localtime(&maintenant);
    char resultat[100];

    if (date == NULL)
        return envoyer_reponse(client, "Erreur de date.");

    strftime(resultat, sizeof(resultat), "%d/%m/%Y %H:%M:%S", date);

    return envoyer_reponse(client, resultat);
}

/* Service 2 : Liste des fichiers */
int service_liste(int client)
{
    DIR *repertoire = opendir(".");
    struct dirent *element;
    char resultat[TAILLE_REPONSE] = "";
    size_t longueur;

    if (repertoire == NULL)
        return envoyer_reponse(client, "Impossible d'ouvrir le repertoire.");

    while ((element = readdir(repertoire)) != NULL) {
        longueur = strlen(resultat);

        if (longueur + strlen(element->d_name) + 2 < sizeof(resultat))
            snprintf(resultat + longueur, sizeof(resultat) - longueur,
                     "%s\n", element->d_name);
    }

    closedir(repertoire);

    if (resultat[0] == '\0')
        strcpy(resultat, "Le repertoire est vide.");

    return envoyer_reponse(client, resultat);
}

/* Service 3 : Lecture d'un fichier */
int service_contenu(int client)
{
    char nom_fichier[TAILLE_NOM_FICHIER] = {0};
    char resultat[TAILLE_REPONSE];
    FILE *fichier;
    size_t taille;

    if (lire_complet(client, nom_fichier, sizeof(nom_fichier)) <= 0)
        return 0;

    if (memchr(nom_fichier, '\0', sizeof(nom_fichier)) == NULL)
        return envoyer_reponse(client, "Nom de fichier invalide.");

    fichier = fopen(nom_fichier, "r");

    if (fichier == NULL)
        return envoyer_reponse(client, "Impossible d'ouvrir ce fichier.");

    taille = fread(resultat, 1, sizeof(resultat) - 1, fichier);
    resultat[taille] = '\0';

    if (ferror(fichier))
        strcpy(resultat, "Erreur pendant la lecture.");
    else if (taille == 0)
        strcpy(resultat, "Le fichier est vide.");

    fclose(fichier);

    return envoyer_reponse(client, resultat);
}

/* Service 4 : Temps depuis connexion */
int service_temps(int client, time_t debut)
{
    char resultat[100];

    snprintf(resultat, sizeof(resultat),
             "Temps ecoule : %ld secondes.",
             (long)difftime(time(NULL), debut));

    return envoyer_reponse(client, resultat);
}

/* Traitement d'un client */
void traiter_client(int client)
{
    struct Identifiants id;
    int resultat, choix;
    time_t debut;

    memset(&id, 0, sizeof(id));

    if (lire_complet(client, &id, sizeof(id)) <= 0)
        return;

    resultat =
        memchr(id.utilisateur, '\0', sizeof(id.utilisateur)) != NULL &&
        memchr(id.motdepasse, '\0', sizeof(id.motdepasse)) != NULL
        ? verifier_utilisateur(id.utilisateur, id.motdepasse) : 0;

    memset(&id, 0, sizeof(id));

    if (ecrire_complet(client, &resultat, sizeof(int)) <= 0 || !resultat) {
        printf("Authentification refusee.\n");
        return;
    }

    printf("Authentification reussie. PID : %d\n", getpid());
    debut = time(NULL);

    while (lire_complet(client, &choix, sizeof(int)) > 0) {
        int ok = 1;

        switch (choix) {
            case SERVICE_DATE:
                ok = service_date(client);
                break;

            case SERVICE_LISTE:
                ok = service_liste(client);
                break;

            case SERVICE_CONTENU:
                ok = service_contenu(client);
                break;

            case SERVICE_TEMPS:
                ok = service_temps(client, debut);
                break;

            case SERVICE_FIN:
                printf("Fin de session. PID : %d\n", getpid());
                return;

            default:
                ok = envoyer_reponse(client, "Choix invalide.");
        }

        if (!ok)
            break;
    }

    printf("Client deconnecte. PID : %d\n", getpid());
}

/* Programme principal */
int main(void)
{
    int serveur, client;
    struct sockaddr_in adresse;
    pid_t pid;
    int option = 1;

    serveur = socket(AF_INET, SOCK_STREAM, 0);

    if (serveur < 0) {
        perror("Erreur socket");
        return 1;
    }

    setsockopt(serveur, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));

    memset(&adresse, 0, sizeof(adresse));
    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(PORT);
    adresse.sin_addr.s_addr = INADDR_ANY;

    if (bind(serveur, (struct sockaddr *)&adresse, sizeof(adresse)) < 0 ||
        listen(serveur, 5) < 0) {
        perror("Erreur serveur");
        close(serveur);
        return 1;
    }

    signal(SIGCHLD, SIG_IGN);

    printf("Serveur TCP multiclient demarre sur le port %d.\n", PORT);

    while (1) {
        printf("\nEn attente d'un client...\n");

        client = accept(serveur, NULL, NULL);

        if (client < 0) {
            perror("Erreur accept");
            continue;
        }

        pid = fork();

        if (pid < 0) {
            perror("Erreur fork");
            close(client);
        }
        else if (pid == 0) {
            close(serveur);
            traiter_client(client);
            close(client);
            exit(0);
        }
        else {
            close(client);
            printf("Nouveau processus : PID %d\n", pid);
        }
    }

    close(serveur);
    return 0;
}
