
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <dirent.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "protocole.h"
#include "authentification.h"

#define NB_SERVEURS 4

int ports[] = {5001, 5002, 5003, 5004};

char *noms[] = {"date", "liste", "contenu", "temps"};

int services[] = {
    SERVICE_DATE,
    SERVICE_LISTE,
    SERVICE_CONTENU,
    SERVICE_TEMPS
};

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

int envoyer_reponse(int client, const char *message)
{
    int taille = strlen(message);

    return ecrire_complet(client, &taille, sizeof(int)) > 0 &&
           ecrire_complet(client, message, taille) > 0;
}

/* Service Date */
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

/* Service Liste */
int service_liste(int client)
{
    DIR *rep = opendir(".");
    struct dirent *element;
    char resultat[TAILLE_REPONSE] = "";
    size_t longueur;

    if (rep == NULL)
        return envoyer_reponse(client, "Impossible d'ouvrir le repertoire.");

    while ((element = readdir(rep)) != NULL) {
        longueur = strlen(resultat);

        if (longueur + strlen(element->d_name) + 2 < sizeof(resultat))
            snprintf(resultat + longueur, sizeof(resultat) - longueur,
                     "%s\n", element->d_name);
    }

    closedir(rep);

    if (resultat[0] == '\0')
        strcpy(resultat, "Repertoire vide.");

    return envoyer_reponse(client, resultat);
}

/* Service Contenu */
int service_contenu(int client)
{
    char nom[TAILLE_NOM_FICHIER] = {0};
    char resultat[TAILLE_REPONSE];
    FILE *fichier;
    size_t taille;

    if (lire_complet(client, nom, sizeof(nom)) <= 0)
        return 0;

    if (memchr(nom, '\0', sizeof(nom)) == NULL)
        return envoyer_reponse(client, "Nom de fichier invalide.");

    fichier = fopen(nom, "r");

    if (fichier == NULL)
        return envoyer_reponse(client, "Impossible d'ouvrir ce fichier.");

    taille = fread(resultat, 1, sizeof(resultat) - 1, fichier);
    resultat[taille] = '\0';

    if (ferror(fichier))
        strcpy(resultat, "Erreur de lecture.");
    else if (taille == 0)
        strcpy(resultat, "Fichier vide.");

    fclose(fichier);

    return envoyer_reponse(client, resultat);
}

/* Service Temps */
int service_temps(int client, time_t debut)
{
    char resultat[100];

    snprintf(resultat, sizeof(resultat),
             "Temps ecoule : %ld secondes.",
             (long)difftime(time(NULL), debut));

    return envoyer_reponse(client, resultat);
}

/* Traitement d'un client */
void traiter_client(int client, int service)
{
    struct Identifiants id = {0};
    int resultat, choix;
    time_t debut = time(NULL);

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

    printf("Client authentifie. PID : %d\n", getpid());

    while (lire_complet(client, &choix, sizeof(int)) > 0) {
        int ok = 1;

        if (choix == SERVICE_FIN)
            break;

        if (choix != service) {
            ok = envoyer_reponse(client, "Service non disponible.");
        }
        else {
            switch (service) {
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
            }
        }

        if (!ok)
            break;
    }

    printf("Client deconnecte. PID : %d\n", getpid());
}

int main(int argc, char *argv[])
{
    int serveur, client, i, service = 0, port = 0;
    int option = 1;
    struct sockaddr_in adresse = {0};
    pid_t pid;

    /* Choisir le serveur */
    if (argc != 2) {
        printf("Utilisation : %s date|liste|contenu|temps\n", argv[0]);
        return 1;
    }

    for (i = 0; i < NB_SERVEURS; i++) {
        if (strcmp(argv[1], noms[i]) == 0) {
            service = services[i];
            port = ports[i];
            break;
        }
    }

    if (port == 0) {
        printf("Service inconnu.\n");
        return 1;
    }

    /* Creation du serveur */
    serveur = socket(AF_INET, SOCK_STREAM, 0);

    if (serveur < 0) {
        perror("Erreur socket");
        return 1;
    }

    setsockopt(serveur, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));

    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(port);
    adresse.sin_addr.s_addr = INADDR_ANY;

    if (bind(serveur, (struct sockaddr *)&adresse, sizeof(adresse)) < 0 ||
        listen(serveur, 5) < 0) {
        perror("Erreur serveur");
        close(serveur);
        return 1;
    }

    signal(SIGCHLD, SIG_IGN);

    printf("Serveur %s demarre sur le port %d.\n", argv[1], port);

    /* Accepter plusieurs clients */
    while (1) {
        printf("En attente d'un client...\n");

        client = accept(serveur, NULL, NULL);

        if (client < 0) {
            if (errno == EINTR)
                continue;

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
            traiter_client(client, service);
            close(client);
            exit(0);
        }
        else {
            close(client);
            printf("Nouveau client. PID : %d\n", pid);
        }
    }

    close(serveur);
    return 0;
}
