
#ifndef PROTOCOLE_H
#define PROTOCOLE_H

#include "authentification.h"

#define PORT 5000
#define TAILLE_NOM_FICHIER 256
#define TAILLE_REPONSE 65536

#define SERVICE_FIN 0
#define SERVICE_DATE 1
#define SERVICE_LISTE 2
#define SERVICE_CONTENU 3
#define SERVICE_TEMPS 4

struct Identifiants {
    char utilisateur[TAILLE_UTILISATEUR];
    char motdepasse[TAILLE_MOTDEPASSE];
};

#endif
