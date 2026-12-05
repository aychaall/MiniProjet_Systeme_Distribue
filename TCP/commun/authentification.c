
#include <stdio.h>
#include <string.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>

#include "authentification.h"

#define TAILLE_SEL 16
#define TAILLE_HASH 32
#define ITERATIONS 600000

/* Convertir des octets en hexadecimal */
void vers_hex(const unsigned char *donnees,
              int taille, char *resultat)
{
    int i;

    for (i = 0; i < taille; i++) {
        sprintf(resultat + (i * 2), "%02x", donnees[i]);
    }

    resultat[taille * 2] = '\0';
}

/* Generer un sel aleatoire et le hash */
int generer_hash(const char *motdepasse,
                 char *sel_hex,
                 char *hash_hex)
{
    unsigned char sel[TAILLE_SEL];
    unsigned char hash[TAILLE_HASH];

    /* Generation d'un sel aleatoire */
    if (RAND_bytes(sel, TAILLE_SEL) != 1)
        return 0;

    /* Calcul du hash PBKDF2 */
    if (PKCS5_PBKDF2_HMAC(
            motdepasse,
            strlen(motdepasse),
            sel,
            TAILLE_SEL,
            ITERATIONS,
            EVP_sha256(),
            TAILLE_HASH,
            hash) != 1) {
        return 0;
    }

    vers_hex(sel, TAILLE_SEL, sel_hex);
    vers_hex(hash, TAILLE_HASH, hash_hex);

    return 1;
}

/* Verifier les identifiants */
int verifier_utilisateur(const char *utilisateur,
                         const char *motdepasse)
{
    FILE *fichier;
    char ligne[200];
    char nom[TAILLE_UTILISATEUR];
    char sel_hex[33];
    char hash_hex[65];

    unsigned char sel[TAILLE_SEL];
    unsigned char hash_calcule[TAILLE_HASH];
    unsigned char hash_stocke[TAILLE_HASH];

    int i;
    int trouve = 0;

    fichier = fopen("../commun/utilisateurs.txt", "r");

    if (fichier == NULL) {
        perror("Erreur ouverture utilisateurs.txt");
        return 0;
    }

    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {

        if (sscanf(ligne, "%49[^:]:%32[0-9a-f]:%64[0-9a-f]",
                   nom, sel_hex, hash_hex) != 3)
            continue;

        if (strcmp(nom, utilisateur) != 0)
            continue;

        /* Reconstruire le sel depuis son hexadecimal */
        for (i = 0; i < TAILLE_SEL; i++) {
            sscanf(sel_hex + (i * 2), "%2hhx", &sel[i]);
        }

        /* Reconstruire le hash stocke */
        for (i = 0; i < TAILLE_HASH; i++) {
            sscanf(hash_hex + (i * 2), "%2hhx",
                   &hash_stocke[i]);
        }

        /* Calculer le hash du mot de passe saisi */
        if (PKCS5_PBKDF2_HMAC(
                motdepasse,
                strlen(motdepasse),
                sel,
                TAILLE_SEL,
                ITERATIONS,
                EVP_sha256(),
                TAILLE_HASH,
                hash_calcule) != 1) {
            break;
        }

        /* Comparaison securisee */
        if (CRYPTO_memcmp(hash_calcule, hash_stocke,
                          TAILLE_HASH) == 0) {
            trouve = 1;
        }

        break;
    }

    fclose(fichier);

    return trouve;
}
