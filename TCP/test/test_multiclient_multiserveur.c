
#include "test_commun.h"
#include <sys/wait.h>

#define NB_CLIENTS 6

int main(void)
{
    char user[TAILLE_UTILISATEUR];
    char pass[TAILLE_MOTDEPASSE];

    int ports[NB_CLIENTS] = {
        5001, 5002, 5003, 5004, 5001, 5001
    };

    int services[NB_CLIENTS] = {
        SERVICE_DATE,
        SERVICE_LISTE,
        SERVICE_CONTENU,
        SERVICE_TEMPS,
        SERVICE_DATE,
        SERVICE_DATE
    };

    const char *noms[NB_CLIENTS] = {
        "DATE - Client 1",
        "LISTE - Client 2",
        "CONTENU - Client 3",
        "TEMPS - Client 4",
        "DATE - Client 5",
        "DATE - Client 6"
    };

    pid_t clients[NB_CLIENTS];
    int resultats[NB_CLIENTS];
    int ok = 1;

    if (!ouvrir_rapport("resultats_multiclient_multiserveur.txt",
                        "MULTICLIENT / MULTISERVEUR"))
        return 1;

    if (!saisir_identifiants(user, pass)) {
        fclose(rapport);
        return 1;
    }

    printf("\n========== SCENARIO ==========\n");
    printf("Client 1 -> DATE (5001)\n");
    printf("Client 2 -> LISTE (5002)\n");
    printf("Client 3 -> CONTENU (5003)\n");
    printf("Client 4 -> TEMPS (5004)\n");
    printf("Client 5 -> DATE (5001)\n");
    printf("Client 6 -> DATE (5001)\n");
    printf("\nSix clients sont lances en parallele.\n");
    printf("==============================\n\n");

    fflush(stdout);

    for (int i = 0; i < NB_CLIENTS; i++) {
        clients[i] = fork();

        if (clients[i] == 0) {
            char reponse[TAILLE_BUFFER];

            printf("[CLIENT %d] Connexion : %s\n",
                   i + 1, noms[i]);
            fflush(stdout);

            int sock = connecter(ports[i]);

            if (sock < 0) {
                printf("[CLIENT %d] Echec de connexion.\n", i + 1);
                fflush(stdout);
                _exit(1);
            }

            if (!authentifier(sock, user, pass)) {
                printf("[CLIENT %d] Echec d'authentification.\n",
                       i + 1);
                fflush(stdout);
                close(sock);
                _exit(1);
            }

            printf("[CLIENT %d] Authentification reussie.\n",
                   i + 1);
            fflush(stdout);

            const char *fichier =
                services[i] == SERVICE_CONTENU
                ? "fichier1.txt" : NULL;

            int test = tester_service(
                sock, services[i], fichier, reponse
            );

            if (test) {
                printf("[CLIENT %d] %s : REUSSI\n",
                       i + 1, noms[i]);
                printf("       Reponse : %s\n", reponse);
            } else {
                printf("[CLIENT %d] %s : ECHEC\n",
                       i + 1, noms[i]);
            }

            fflush(stdout);
            fermer_connexion(sock);
            _exit(test ? 0 : 1);
        }

        if (clients[i] < 0) {
            printf("[ERREUR] Creation du client %d impossible.\n",
                   i + 1);
            fflush(stdout);
            ok = 0;
        }
    }

    for (int i = 0; i < NB_CLIENTS; i++) {
        resultats[i] = 1;

        if (clients[i] > 0) {
            if (waitpid(clients[i], &resultats[i], 0) < 0) {
                printf("[ERREUR] Attente du client %d impossible.\n",
                       i + 1);
                ok = 0;
            } else if (!WIFEXITED(resultats[i]) ||
                       WEXITSTATUS(resultats[i]) != 0) {
                printf("[ECHEC] Client %d (%s).\n",
                       i + 1, noms[i]);
                ok = 0;
            }
        } else {
            ok = 0;
        }
    }

    afficher_resultat(
        "Acces simultane aux quatre serveurs",
        ok,
        "Trois clients accedent au serveur DATE."
    );

    memset(pass, 0, sizeof(pass));
    terminer_tests();

    return echoues == 0 ? 0 : 1;
}
