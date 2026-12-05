
#include "test_commun.h"

int main(void)
{
    char utilisateur[TAILLE_UTILISATEUR];
    char motdepasse[TAILLE_MOTDEPASSE];

    int ports[4] = {5001, 5002, 5003, 5004};

    const char *noms[4] = {
        "Connexion serveur Date",
        "Connexion serveur Liste",
        "Connexion serveur Contenu",
        "Connexion serveur Temps"
    };

    int sockets[4] = {-1, -1, -1, -1};

    if (!ouvrir_rapport("resultats_multiclient_multiserveur.txt",
                       "TEST MULTICLIENT / MULTISERVEUR"))
        return 1;

    if (!saisir_identifiants(utilisateur, motdepasse)) {
    fclose(rapport);
    return 1;
}

    int connexion_ok = 1;

    for (int i = 0; i < 4; i++) {
        sockets[i] = connecter(ports[i]);

        afficher_resultat(noms[i], sockets[i] >= 0, NULL);

        if (sockets[i] < 0) {
            connexion_ok = 0;
            break;
        }
    }

    if (!connexion_ok)
        goto fin;

    int authentification_ok = 1;

    for (int i = 0; i < 4; i++) {
        int ok = authentifier(sockets[i], utilisateur, motdepasse);

        if (i == 0)
            afficher_resultat("Authentification", ok, NULL);

        if (!ok) {
            authentification_ok = 0;
            break;
        }
    }

    if (!authentification_ok) {
        afficher_resultat("Authentification des serveurs", 0,
                          "Au moins un serveur a refuse les identifiants");
        goto fin;
    }

    verifier_service(sockets[0], SERVICE_DATE,
                     "Service date et heure", NULL, NULL);

    verifier_service(sockets[1], SERVICE_LISTE,
                     "Service liste des fichiers", NULL, NULL);

    verifier_service(sockets[2], SERVICE_CONTENU,
                     "Service lecture fichier",
                     "fichier1.txt",
                     "premier fichier");

    verifier_service(sockets[3], SERVICE_TEMPS,
                     "Service temps ecoule", NULL, NULL);

fin:
    for (int i = 0; i < 4; i++) {
        if (sockets[i] >= 0)
            fermer_connexion(sockets[i]);
    }

    memset(motdepasse, 0, sizeof(motdepasse));
    terminer_tests();

    return echoues == 0 ? 0 : 1;
}
