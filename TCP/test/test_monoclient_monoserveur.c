
#include "test_commun.h"
#include <sys/wait.h>

static int client(const char *user, const char *pass,
                  int attente, int numero)
{
    char reponse[TAILLE_BUFFER];

    printf("[CLIENT %d] Connexion...\n", numero);
    fflush(stdout);

    int sock = connecter(5000);

    if (sock < 0)
        return 0;

    if (!authentifier(sock, user, pass)) {
        printf("[CLIENT %d] Authentification echouee.\n", numero);
        close(sock);
        return 0;
    }

    printf("[CLIENT %d] Authentification reussie.\n", numero);
    fflush(stdout);

    if (attente > 0) {
        printf("[CLIENT %d] Occupation pendant %d secondes.\n",
               numero, attente);
        fflush(stdout);
        sleep(attente);
    }

    printf("[CLIENT %d] Demande du service DATE.\n", numero);
    fflush(stdout);

    int ok = tester_service(sock, SERVICE_DATE, NULL, reponse);

    if (ok)
        printf("[CLIENT %d] Reponse : %s\n", numero, reponse);

    fermer_connexion(sock);
    fflush(stdout);

    return ok;
}

int main(void)
{
    char user[TAILLE_UTILISATEUR];
    char pass[TAILLE_MOTDEPASSE];

    if (!ouvrir_rapport("resultats_monoclient_monoserveur.txt",
                        "MONOCLIENT / MONOSERVEUR"))
        return 1;

    if (!saisir_identifiants(user, pass)) {
        fclose(rapport);
        return 1;
    }

    printf("\n========== SCENARIO ==========\n");
    printf("Client 1 : occupe le serveur pendant 3 secondes.\n");
    printf("Client 2 : attend la fin du traitement du client 1.\n");
    printf("==============================\n\n");

    fflush(stdout);

    pid_t c1 = fork();

    if (c1 == 0)
        _exit(client(user, pass, 3, 1) ? 0 : 1);

    if (c1 < 0) {
        perror("Erreur fork client 1");
        memset(pass, 0, sizeof(pass));
        terminer_tests();
        return 1;
    }

    sleep(1);

    pid_t c2 = fork();

    if (c2 == 0)
        _exit(client(user, pass, 0, 2) ? 0 : 1);

    if (c2 < 0)
        perror("Erreur fork client 2");

    int s1 = 1, s2 = 1;

    waitpid(c1, &s1, 0);

    if (c2 > 0)
        waitpid(c2, &s2, 0);

    int ok = WIFEXITED(s1) && WEXITSTATUS(s1) == 0;

    if (c2 > 0)
        ok = ok && WIFEXITED(s2) && WEXITSTATUS(s2) == 0;
    else
        ok = 0;

    afficher_resultat("Traitement successif des deux clients", ok, NULL);

    memset(pass, 0, sizeof(pass));
    terminer_tests();

    return echoues == 0 ? 0 : 1;
}
