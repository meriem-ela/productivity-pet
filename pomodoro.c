#include "pomodoro.h"
#include "dessiner_texte.h"

/* ======================================================================
 * Variables du pomodoro
 * ====================================================================== */
int   pomo_etat = POMO_REGLAGE;     /* POMO_REGLAGE, POMO_MARCHE ou POMO_PAUSE */
char  pomo_saisie[2][3];            /* [0] = heures, [1] = minutes (2 chiffres + '\0') */
int   pomo_len[2];                  /* nombre de chiffres tapés dans chaque champ */
int   pomo_champ = 0;               /* champ actif : 0 = heures, 1 = minutes */
int   pomo_duree_totale = 0;        /* durée choisie, en secondes */
float pomo_reste = 0.0f;            /* temps restant, en secondes */

/* Mise en page de la fenêtre (480 x 680).
 * Le cercle du fond est centré en (240, 350), rayon intérieur environ 126. */
const SDL_FRect pomo_zone_heures  = {140.0f, 440.0f, 78.0f, 50.0f},
                pomo_zone_minutes = {262.0f, 440.0f, 78.0f, 50.0f},
                pomo_bouton_start = {140.0f, 725.0f, 200.0f, 55.0f},
                pomo_bouton_reset = {140.0f, 800.0f, 200.0f, 55.0f};


/* ======================================================================
 * Remise à zéro (appelée une fois dans main)
 * ====================================================================== */
void pomodoro_init(void)
{
    pomo_etat = POMO_REGLAGE;
    pomo_saisie[0][0] = '\0';
    pomo_saisie[1][0] = '\0';
    pomo_len[0] = 0;
    pomo_len[1] = 0;
    pomo_champ = 0;
    pomo_duree_totale = 0;
    pomo_reste = 0.0f;
}


/* ======================================================================
 * Lit les deux champs, calcule la durée en secondes et lance le chrono
 * ====================================================================== */
void pomodoro_demarrer(void)
{
    int heures  = SDL_atoi(pomo_saisie[0]);      /* texte -> nombre ("" donne 0) */
    int minutes = SDL_atoi(pomo_saisie[1]);
    int total   = heures * 3600 + minutes * 60;

    if (total > POMO_MAX_HEURES * 3600)
    {
        total = POMO_MAX_HEURES * 3600;
    }
    if (total <= 0)
    {
        return;                                  /* rien à chronométrer */
    }

    /* on réécrit les champs : 90 minutes devient 1 h 30 */
    SDL_snprintf(pomo_saisie[0], sizeof(pomo_saisie[0]), "%d", total / 3600);
    SDL_snprintf(pomo_saisie[1], sizeof(pomo_saisie[1]), "%d", (total % 3600) / 60);
    pomo_len[0] = (int)SDL_strlen(pomo_saisie[0]);
    pomo_len[1] = (int)SDL_strlen(pomo_saisie[1]);

    pomo_duree_totale = total;
    pomo_reste = (float)total;
    pomo_etat = POMO_MARCHE;
}


/* ======================================================================
 * Événements de la fenêtre Pomodoro
 * ====================================================================== */
void pomodoro_evenement(SDL_Event event, Uint32 id_fenetre)
{
    /* chiffres tapés (seulement en mode réglage) */
    if (event.type == SDL_EVENT_TEXT_INPUT && event.text.windowID == id_fenetre && pomo_etat == POMO_REGLAGE)
    {
        int n = (int)SDL_strlen(event.text.text);
        for (int i = 0; i < n; i++)
        {
            char c = event.text.text[i];
            if (c >= '0' && c <= '9' && pomo_len[pomo_champ] < 2)
            {
                pomo_saisie[pomo_champ][pomo_len[pomo_champ]] = c;
                pomo_len[pomo_champ]++;
                pomo_saisie[pomo_champ][pomo_len[pomo_champ]] = '\0';

                /* heures complètes (2 chiffres) : on passe aux minutes */
                if (pomo_champ == 0 && pomo_len[0] == 2)
                {
                    pomo_champ = 1;
                }
            }
        }
    }

    /* touches spéciales (seulement en mode réglage) */
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == id_fenetre && pomo_etat == POMO_REGLAGE)
    {
        if (event.key.key == SDLK_BACKSPACE)
        {
            if (pomo_len[pomo_champ] > 0)
            {
                pomo_len[pomo_champ]--;
                pomo_saisie[pomo_champ][pomo_len[pomo_champ]] = '\0';
            }
            else if (pomo_champ == 1)
            {
                pomo_champ = 0;                  /* minutes vides : retour aux heures */
            }
        }

        if (event.key.key == SDLK_TAB)
        {
            pomo_champ = 1 - pomo_champ;         /* 0 devient 1, 1 devient 0 */
        }

        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)
        {
            if (pomo_champ == 0)
            {
                pomo_champ = 1;
            }
            else
            {
                pomodoro_demarrer();
            }
        }
    }

    /* clics */
    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT && event.button.windowID == id_fenetre)
    {
        SDL_FPoint souris = {event.button.x, event.button.y};

        /* clic sur un champ : il devient le champ actif */
        if (pomo_etat == POMO_REGLAGE)
        {
            if (SDL_PointInRectFloat(&souris, &pomo_zone_heures))
            {
                pomo_champ = 0;
            }
            if (SDL_PointInRectFloat(&souris, &pomo_zone_minutes))
            {
                pomo_champ = 1;
            }
        }

        /* bouton START / PAUSE / REPRISE */
        if (SDL_PointInRectFloat(&souris, &pomo_bouton_start))
        {
            if (pomo_etat == POMO_REGLAGE)
            {
                pomodoro_demarrer();
            }
            else if (pomo_etat == POMO_MARCHE)
            {
                pomo_etat = POMO_PAUSE;
            }
            else
            {
                pomo_etat = POMO_MARCHE;
            }
        }

        /* bouton RESET */
        if (SDL_PointInRectFloat(&souris, &pomo_bouton_reset))
        {
            if (pomo_etat == POMO_REGLAGE)
            {
                pomodoro_init();                 /* en réglage : on vide tout */
            }
            else
            {
                pomo_etat = POMO_REGLAGE;        /* chrono lancé : retour au réglage */
                pomo_reste = (float)pomo_duree_totale;   /* la durée choisie est conservée */
            }
        }
    }
}


/* ======================================================================
 * Fait avancer le chrono. Renvoie les tokens gagnés (0 si pas fini).
 * ====================================================================== */
int pomodoro_maj(float dt)
{
    if (pomo_etat != POMO_MARCHE)
    {
        return 0;
    }

    pomo_reste = pomo_reste - dt;
    if (pomo_reste > 0.0f)
    {
        return 0;
    }

    /* chrono terminé : 1 token par tranche de 5 minutes, au moins 1 */
    int gagnes = pomo_duree_totale / POMO_SECONDES_PAR_TOKEN;
    if (gagnes < 1)
    {
        gagnes = 1;
    }
    pomo_etat = POMO_REGLAGE;
    pomo_reste = (float)pomo_duree_totale;
    return gagnes;
}


/* ======================================================================
 * Dessin d'un champ (heures ou minutes). numero : 0 = heures, 1 = minutes
 * ====================================================================== */
void pomodoro_dessiner_champ(SDL_Renderer *render, SDL_FRect zone, int numero)
{
    char texte[8];
    int actif = 0;
    if (pomo_champ == numero)
    {
        actif = 1;
    }

    /* fond crème + contour bleu nuit */
    SDL_SetRenderDrawColor(render, 255, 252, 246, 255);
    SDL_RenderFillRect(render, &zone);
    SDL_SetRenderDrawColor(render, 38, 30, 78, 255);
    SDL_RenderRect(render, &zone);

    /* champ actif : deuxième cadre, un peu plus grand */
    if (actif == 1)
    {
        SDL_FRect cadre = {zone.x - 3.0f, zone.y - 3.0f, zone.w + 6.0f, zone.h + 6.0f};
        SDL_RenderRect(render, &cadre);
    }

    if (pomo_len[numero] == 0 && actif == 0)
    {
        /* champ vide et inactif : "00" en gris */
        SDL_SetRenderDrawColor(render, 170, 160, 185, 255);
        SDL_snprintf(texte, sizeof(texte), "00");
    }
    else
    {
        /* curseur clignotant : '_' pendant 500 ms, puis ' ' pendant 500 ms */
        char curseur[2] = " ";
        if (actif == 1 && pomo_len[numero] < 2 && (SDL_GetTicks() / 500) % 2 == 0)
        {
            curseur[0] = '_';
        }
        SDL_snprintf(texte, sizeof(texte), "%s%s", pomo_saisie[numero], curseur);
    }
    dessiner_texte(render, zone.x + 7.0f, zone.y + 9.0f, 4.0f, texte);
}


/* ======================================================================
 * Dessin de toute la fenêtre Pomodoro (sans SDL_RenderPresent)
 * ====================================================================== */
void pomodoro_dessiner(SDL_Renderer *render, SDL_Texture *fond)
{
    char texte[16];
    char texte_bouton[10];

    SDL_RenderTexture(render, fond, NULL, NULL);

    if (pomo_etat == POMO_REGLAGE)
    {
        /* les deux champs, le ":" entre eux et les petites étiquettes */
        pomodoro_dessiner_champ(render, pomo_zone_heures, 0);
        pomodoro_dessiner_champ(render, pomo_zone_minutes, 1);
        SDL_SetRenderDrawColor(render, 38, 30, 78, 255);
        dessiner_texte(render, 224.0f, 449.0f, 4.0f, ":");
        dessiner_texte(render, 171.0f, 500.0f, 2.0f, "h");
        dessiner_texte(render, 277.0f, 500.0f, 2.0f, "min");
    }
    else
    {
        /* temps restant : on découpe les secondes en heures, minutes, secondes */
        int sec = (int)SDL_ceilf(pomo_reste);
        int h = sec / 3600;
        int m = (sec % 3600) / 60;
        int s = sec % 60;

        if (h > 0)
        {
            SDL_snprintf(texte, sizeof(texte), "%d:%02d:%02d", h, m, s);
        }
        else
        {
            SDL_snprintf(texte, sizeof(texte), "%02d:%02d", m, s);
        }

        SDL_SetRenderDrawColor(render, 38, 30, 78, 255);
        dessiner_texte(render, 240.0f - (float)SDL_strlen(texte) * 16.0f, 334.0f, 4.0f, texte);

        if (pomo_etat == POMO_PAUSE)
        {
            dessiner_texte(render, 176.0f, 385.0f, 2.0f, "EN PAUSE");
        }
    }

    /* les deux boutons */
    SDL_SetRenderDrawColor(render, 38, 30, 78, 255);
    SDL_RenderFillRect(render, &pomo_bouton_start);
    SDL_RenderFillRect(render, &pomo_bouton_reset);
    SDL_SetRenderDrawColor(render, 255, 255, 255, 255);

    if (pomo_etat == POMO_MARCHE)
    {
        SDL_snprintf(texte_bouton, sizeof(texte_bouton), "PAUSE");
    }
    else if (pomo_etat == POMO_PAUSE)
    {
        SDL_snprintf(texte_bouton, sizeof(texte_bouton), "REPRISE");
    }
    else
    {
        SDL_snprintf(texte_bouton, sizeof(texte_bouton), "START");
    }
    /* centrage : une lettre fait 8 x 3 = 24 px, donc la moitié du texte = longueur x 12 */
    dessiner_texte(render, 240.0f - (float)SDL_strlen(texte_bouton) * 12.0f, 740.0f, 3.0f, texte_bouton);
    dessiner_texte(render, 240.0f - 5.0f * 12.0f, 815.0f, 3.0f, "RESET");
}