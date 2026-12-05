
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include "saisie.h"

void saisir_mot_de_passe(char *motdepasse, int taille)
{
    struct termios ancien, nouveau;
    int c;
    int i = 0;

    if (tcgetattr(STDIN_FILENO, &ancien) == -1) {
        perror("Erreur terminal");
        motdepasse[0] = '\0';
        return;
    }

    nouveau = ancien;

    /* Desactiver affichage et mode canonique */
    nouveau.c_lflag &= ~(ECHO | ICANON);

    nouveau.c_cc[VMIN] = 1;
    nouveau.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &nouveau) == -1) {
        perror("Erreur terminal");
        motdepasse[0] = '\0';
        return;
    }

    printf("Mot de passe : ");
    fflush(stdout);

    while ((c = getchar()) != '\n' && c != EOF) {

        if (c == 127 || c == 8) {
            if (i > 0) {
                i--;
                printf("\b \b");
                fflush(stdout);
            }
        }
        else if (c >= 32 && c <= 126 && i < taille - 1) {
            motdepasse[i++] = c;
            printf("*");
            fflush(stdout);
        }
    }

    motdepasse[i] = '\0';

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &ancien);

    printf("\n");
}
