
#include "test_commun.h"

int main(void)
{
    char utilisateur[TAILLE_UTILISATEUR];
    char motdepasse[TAILLE_MOTDEPASSE];

    if (!ouvrir_rapport("resultats_multiclient_monoserveur.txt",
                       "TEST MULTICLIENT / MONOSERVEUR"))
        return 1;

   if (!saisir_identifiants(utilisateur, motdepasse)) {
    fclose(rapport);
    return 1;
}

    int sock = connecter(5000);

    afficher_resultat("Connexion au serveur", sock >= 0, NULL);

    if (sock < 0)
        goto fin;

    int ok = authentifier(sock, utilisateur, motdepasse);
    afficher_resultat("Authentification", ok, NULL);

    if (!ok) {
        fermer_connexion(sock);
        goto fin;
    }

    verifier_service(sock, SERVICE_DATE,
                     "Service date et heure", NULL, NULL);

    verifier_service(sock, SERVICE_LISTE,
                     "Service liste des fichiers", NULL, NULL);

    verifier_service(sock, SERVICE_CONTENU,
                     "Service lecture fichier",
                     "fichier1.txt",
                     "premier fichier");

    verifier_service(sock, SERVICE_TEMPS,
                     "Service temps ecoule", NULL, NULL);

    fermer_connexion(sock);

fin:
    memset(motdepasse, 0, sizeof(motdepasse));
    terminer_tests();
    return echoues == 0 ? 0 : 1;
}
