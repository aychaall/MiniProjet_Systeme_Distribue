
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "authentification.h"
#include "saisie.h"

int main()
{
    char utilisateur[TAILLE_UTILISATEUR];
    char motdepasse[TAILLE_MOTDEPASSE];

    char sel[33];
    char hash[65];

    FILE *fichier;

    printf("===== CREATION UTILISATEUR =====\n");

    printf("Nom utilisateur : ");

    if (fgets(utilisateur, sizeof(utilisateur), stdin) == NULL)
        return 1;

    utilisateur[strcspn(utilisateur, "\n")] = '\0';

    if (strlen(utilisateur) == 0 ||
        strchr(utilisateur, ':') != NULL) {
        printf("Nom utilisateur invalide.\n");
        return 1;
    }

    saisir_mot_de_passe(motdepasse, sizeof(motdepasse));

    if (strlen(motdepasse) == 0) {
        printf("Mot de passe vide interdit.\n");
        return 1;
    }

    /* Generer le hash */
    if (!generer_hash(motdepasse, sel, hash)) {
        printf("Erreur de generation du hash.\n");
        return 1;
    }

    /* Ajouter l'utilisateur au fichier */
    fichier = fopen("../commun/utilisateurs.txt", "a");

    if (fichier == NULL) {
        perror("Erreur ouverture fichier");
        return 1;
    }

    fprintf(fichier, "%s:%s:%s\n",
            utilisateur, sel, hash);

    fclose(fichier);

    /* Effacer le mot de passe de la memoire */
    memset(motdepasse, 0, sizeof(motdepasse));

    printf("Utilisateur ajoute avec succes !\n");

    return 0;
}
