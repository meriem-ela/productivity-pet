#ifndef POMODORO_H
#define POMODORO_H

#include <SDL3/SDL.h>

#define POMO_MAX_HEURES          12     /* durée maximale qu'on peut choisir */
#define POMO_SECONDES_PAR_TOKEN  300    /* 1 token gagné par tranche de 5 minutes */

/* les trois états du pomodoro */
#define POMO_REGLAGE   0                /* l'utilisateur tape sa durée */
#define POMO_MARCHE    1                /* le chrono défile */
#define POMO_PAUSE     2                /* le chrono est arrêté en cours de route */

/* À appeler une fois dans main, avant la boucle. */
void pomodoro_init(void);

/* À appeler pour chaque événement quand la fenêtre Pomodoro est ouverte.
 * id_fenetre = SDL_GetWindowID(POMMODORO). */
void pomodoro_evenement(SDL_Event event, Uint32 id_fenetre);

/* À appeler à chaque image, fenêtre ouverte ou non.
 * Renvoie le nombre de tokens gagnés (0 tant que le chrono n'est pas fini). */
int pomodoro_maj(float dt);

/* Dessine le fond, les champs (ou le chrono) et les boutons.
 * N'appelle PAS SDL_RenderPresent : c'est main qui le fait ensuite. */
void pomodoro_dessiner(SDL_Renderer *render, SDL_Texture *fond);

#endif