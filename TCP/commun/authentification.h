
#ifndef AUTHENTIFICATION_H
#define AUTHENTIFICATION_H

#define TAILLE_UTILISATEUR 50
#define TAILLE_MOTDEPASSE 128

int generer_hash(const char *motdepasse,
                 char *sel_hex,
                 char *hash_hex);

int verifier_utilisateur(const char *utilisateur,
                         const char *motdepasse);

#endif
