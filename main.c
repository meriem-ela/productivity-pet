#include <stdio.h>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include "play_sound.h"
#include "dessiner_texte.h"
#include "pomodoro.h"

/* ======================================================================
 * Une tâche = un texte + "fait" + "payé" (pour ne pas gagner des tokens
 * en cochant/décochant en boucle).
 * ====================================================================== */
#define MAX_TACHES      50
#define LONGUEUR_TACHE  19      /* 18 caractères + le '\0' (taille de la police debug x2) */
#define RECOMPENSE      10      /* tokens gagnés par tâche terminée */

typedef struct
{
    char texte[LONGUEUR_TACHE];
    int  fait;
    int  paye;
} Tache;
typedef struct
{
    int heurs;
    int  mins;
} temps;

/* Mise en page de la fenêtre TO-DO (480 x 680) */
#define LISTE_X   20
#define LISTE_Y   125
#define LISTE_W   440
#define LISTE_H   330
#define LIGNE_H   46

/* écrit du texte debug avec une échelle, en pixels réels.
 * (SDL_RenderDebugText n'a pas de taille : on joue sur SDL_SetRenderScale.) */
int main(int argc, char *argv[])
{
    /*Initialisation et detection d'erreures de demarage :*/
    setvbuf(stdout, NULL, _IONBF, 0);
    if(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
    {
        printf("erreur initialisation %s: \n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    const int windowW = 480, windowH = 900;

    SDL_Window *window = SDL_CreateWindow("Maquette :", windowW, windowH, SDL_WINDOW_BORDERLESS);
    if(!window)
    {
        printf("erreur window : %s \n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *render = SDL_CreateRenderer(window, NULL);
    if(!render)
    {
        printf("erreur renderer : %s \n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    /*Initialisation et detection d'erreures liees aux son  */
    SDL_AudioSpec wav_spec1;
    Uint8 *wav_data1 = NULL;
    Uint32 wav_len1 = 0;
    SDL_AudioSpec wav_spec2;
    Uint8 *wav_data2 = NULL;
    Uint32 wav_len2 = 0;

    if (!SDL_LoadWAV("ui.wav", &wav_spec1, &wav_data1, &wav_len1)) {
        SDL_Log("Impossible de charger ui.wav : %s", SDL_GetError());
        return 1;
    }
    if (!SDL_LoadWAV("money-sound.wav", &wav_spec2, &wav_data2, &wav_len2)) {
        SDL_Log("Impossible de charger money-sound.wav : %s", SDL_GetError());
        return 1;
    }

    SDL_AudioStream *stream1 = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &wav_spec1, NULL, NULL);
    if (!stream1) {
        printf("erreur audio : %s\n", SDL_GetError());
        return 1;
    }
    SDL_ResumeAudioStreamDevice(stream1);
    SDL_AudioStream *stream2 = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &wav_spec2, NULL, NULL);
    if (!stream2) {
        printf("erreur audio : %s\n", SDL_GetError());
        return 1;
    }
    SDL_ResumeAudioStreamDevice(stream2);
    /*Variables boucle running : */

    int run = 1, pomme_ouvert = 0, List_ouvert = 0, shop_ouvert = 0;
    int nourriture = 0, tokens = 0;
    char texte[64];
    float espace_bord_icone_x = 410.0f;
    float espace_bord_cpt_x = 10.0f;
    const SDL_FRect Fond_Acceuil = {0.0f, 0.0f, 480.0f, 900.0f},
                    icone_shop = {espace_bord_icone_x, 225.0f, 50.0f, 50.0f},
                    icone_pomodoro = {espace_bord_icone_x, 75.0f, 50.0f, 50.0f},
                    icone_list = {espace_bord_icone_x, 150.0f, 50.0f, 50.0f},
                    cpt_food = {espace_bord_cpt_x, 20.0f, 40.0f, 40.0f},
                    cpt_tokens = {espace_bord_cpt_x, 60.0f, 40.0f, 40.0f};

    /* ------------------------------------------------------------------
     * variables to-do liste
     * ------------------------------------------------------------------ */
    Tache taches[MAX_TACHES];
    int   nb_taches = 0;
    char  saisie[LONGUEUR_TACHE] = "";   /* texte en cours de frappe */
    int   saisie_len = 0;                /* longueur en octets du texte */
    float scroll_list = 0.0f;            /* décalage de la molette */
    SDL_Texture *lapin_Image = NULL;
    SDL_Texture *tokens_list_Image = NULL;   /* texture liée à renderLIST */
    SDL_Texture *tokens_pomodoro_Image = NULL;   /* texture liée à renderPOMME */
    SDL_Texture *fond_window_pomodoro = NULL; /* texture liée à renderPOMME */

    /* Zones cliquables / dessinées de la fenêtre TO-DO */
    const SDL_FRect zone_saisie    = {20.0f, 70.0f, 340.0f, 40.0f},
                    bouton_ajouter = {370.0f, 70.0f, 90.0f, 40.0f},
                    zone_liste     = {LISTE_X, LISTE_Y, LISTE_W, LISTE_H},
                    bulle          = {230.0f, 520.0f, 230.0f, 100.0f};
    /* état du pomodoro (voir pomodoro.c) */
    pomodoro_init();

    Uint64 avant = SDL_GetTicks();
    SDL_SetRenderVSync(render, 1);

    SDL_Window *POMMODORO = NULL, *LIST = NULL, *SHOP = NULL;
    SDL_Renderer *renderPOMME = NULL, *renderLIST = NULL, *renderSHOP = NULL;
    SDL_Texture *Fond_Acceuil_Image = IMG_LoadTexture(render, "background.png"),
                *icone_to_do_list_Image = IMG_LoadTexture(render, "To_Do_List_Icone.png"),
                *Icone_Shop_Image = IMG_LoadTexture(render, "Shop_Icone.png"),
                *Pomodoro_icone_Image = IMG_LoadTexture(render, "pomodoro_icone.png"),
                *separateur_image = IMG_LoadTexture(render, "separateur.png"),
                *cpt_food_Image = IMG_LoadTexture(render, "cpt_food_Image.png"),
                *cpt_tokens_Image = IMG_LoadTexture(render, "cpt_tokens_Image.png");
    if (!Fond_Acceuil_Image || !icone_to_do_list_Image || !Pomodoro_icone_Image || !Icone_Shop_Image || !cpt_food_Image || !cpt_tokens_Image)
    {
        printf("erreur texture : %s \n", SDL_GetError());
        SDL_DestroyRenderer(render);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    /*Boucle running : */

    while(run == 1)
    {
        /*1) Evenements : */

        SDL_Event event;
        int ajouter_tache = 0;      /* passe à 1 si Entrée ou bouton "Ajouter" */
        int ajouter_duree = 0;
        while(SDL_PollEvent(&event))
        {
            /* --------------------------------------------------------------
             * on sépare "quitter" et "fermer une fenêtre"
             * -------------------------------------------------------------- */
            Uint32 id_fermer = 0;
            if (event.type == SDL_EVENT_QUIT)
            {
                run = 0;
            }
            if ((event.type == SDL_EVENT_KEY_DOWN) && (event.key.key == SDLK_ESCAPE))
            {
                id_fermer = event.key.windowID;
            }
            if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)      /* clic sur la croix */
            {
                id_fermer = event.window.windowID;
            }

            if (id_fermer != 0)
            {
                if(pomme_ouvert && id_fermer == SDL_GetWindowID(POMMODORO))
                {
                    SDL_StopTextInput(POMMODORO);
                    if (fond_window_pomodoro) { SDL_DestroyTexture(fond_window_pomodoro); fond_window_pomodoro = NULL; }
                    if (tokens_pomodoro_Image) { SDL_DestroyTexture(tokens_pomodoro_Image); tokens_pomodoro_Image = NULL; }
                    SDL_DestroyRenderer(renderPOMME);
                    SDL_DestroyWindow(POMMODORO);
                    POMMODORO = NULL;
                    renderPOMME = NULL;
                    pomme_ouvert = 0;
                }
                else if(List_ouvert && id_fermer == SDL_GetWindowID(LIST))
                {
                    /* fermeture de la fenêtre TO-DO.
                     * On arrête la saisie et on détruit tout ce qui lui appartient.
                     * Les données (taches, nb_taches, tokens) restent dans main :
                     * rien n'est perdu si on rouvre la fenêtre. */
                    SDL_StopTextInput(LIST);
                    if (lapin_Image) { SDL_DestroyTexture(lapin_Image); lapin_Image = NULL; }
                    if (tokens_list_Image) { SDL_DestroyTexture(tokens_list_Image); tokens_list_Image = NULL; }
                    SDL_DestroyRenderer(renderLIST);
                    SDL_DestroyWindow(LIST);
                    LIST = NULL;
                    renderLIST = NULL;
                    List_ouvert = 0;
                }
                else if(shop_ouvert && id_fermer == SDL_GetWindowID(SHOP))
                {
                    SDL_DestroyRenderer(renderSHOP);
                    SDL_DestroyWindow(SHOP);
                    SHOP = NULL;
                    renderSHOP = NULL;
                    shop_ouvert = 0;
                }
                else if(id_fermer == SDL_GetWindowID(window))
                {
                    /*Sinn on ferme la fenetre principale : */
                    run = 0;
                }
            }


            /*Associer les cliques a l'ouverture d'icones : */
            if ((event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) && (event.button.button == SDL_BUTTON_LEFT) && (event.button.windowID == SDL_GetWindowID(window)))
            {
                SDL_FPoint Souris = {event.button.x, event.button.y};
                if (SDL_PointInRectFloat(&Souris, &icone_pomodoro) && (pomme_ouvert == 0))
                {
                    POMMODORO = SDL_CreateWindow("Pommodoro :", 480, 900, 0);
                    renderPOMME = SDL_CreateRenderer(POMMODORO, NULL);
                    if ( POMMODORO && renderPOMME)
                    {           
                        SDL_StartTextInput(POMMODORO);             
                        fond_window_pomodoro = IMG_LoadTexture(renderPOMME, "pomodoro_fond.png"); 
                        tokens_pomodoro_Image = IMG_LoadTexture(renderPOMME, "cpt_tokens_Image.png");
                        play_sound(stream1, wav_data1, wav_len1);
                        pomme_ouvert = 1;
                        if (!fond_window_pomodoro) printf("erreur fond pomodoro : %s\n", SDL_GetError());
                    }
                    else
                    {
                        printf("erreur fenetre POMODORO : %s\n", SDL_GetError());
                        if (renderPOMME) SDL_DestroyRenderer(renderPOMME);
                        if (POMMODORO) SDL_DestroyWindow(POMMODORO);
                        POMMODORO = NULL;
                        renderPOMME = NULL;
                    }
                    
                }

                if (SDL_PointInRectFloat(&Souris, &icone_list) && (List_ouvert == 0))
                {
                    /* ouverture de la fenêtre TO-DO + activation de la saisie */
                    LIST = SDL_CreateWindow("TO-DO :", 480, 680, 0);
                    renderLIST = SDL_CreateRenderer(LIST, NULL);
                    if (LIST && renderLIST)
                    {
                        SDL_StartTextInput(LIST);                         
                        lapin_Image = IMG_LoadTexture(renderLIST, "rabbit.png"); 
                        tokens_list_Image = IMG_LoadTexture(renderLIST, "cpt_tokens_Image.png");
                        play_sound(stream1, wav_data1, wav_len1);
                        List_ouvert = 1;
                    }
                    else
                    {
                        printf("erreur fenetre TO-DO : %s\n", SDL_GetError());
                        if (renderLIST) SDL_DestroyRenderer(renderLIST);
                        if (LIST) SDL_DestroyWindow(LIST);
                        LIST = NULL;
                        renderLIST = NULL;
                    }
                }

                if (SDL_PointInRectFloat(&Souris, &icone_shop) && (shop_ouvert == 0))
                {
                    SHOP = SDL_CreateWindow("SHOP :", 400, 400, 0);
                    renderSHOP = SDL_CreateRenderer(SHOP, NULL);
                    play_sound(stream1, wav_data1, wav_len1);
                    shop_ouvert = 1;
                }
            }

            /* ==============================================================
             * EVENEMENTS DE LA FENETRE to_do_list
             * ============================================================== */
            if (List_ouvert)
            {
                Uint32 id_list = SDL_GetWindowID(LIST);

                /* texte tapé (SDL_EVENT_TEXT_INPUT gère les accents/majuscules) */
                if (event.type == SDL_EVENT_TEXT_INPUT && event.text.windowID == id_list)
                {
                    int n = (int)SDL_strlen(event.text.text);
                    if (saisie_len + n < LONGUEUR_TACHE)          /* il reste de la place */
                    {
                        SDL_strlcat(saisie, event.text.text, sizeof(saisie));
                        saisie_len = (int)SDL_strlen(saisie);
                    }
                }

                /*  touches spéciales (effacer / valider) */
                if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == id_list)
                {
                    if (event.key.key == SDLK_BACKSPACE && saisie_len > 0)
                    {
                        /* on recule d'un octet, puis tant que c'est un octet de
                         * continuation UTF-8 (10xxxxxx) on recule encore : on efface
                         * ainsi un caractère entier, même avec un accent */
                        saisie_len--;
                        while (saisie_len > 0 && (saisie[saisie_len] & 0xC0) == 0x80)
                        {
                            saisie_len--;
                        }
                        saisie[saisie_len] = '\0';
                    }
                    if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)
                    {
                        ajouter_tache = 1;                         /* traité après la boucle d'événements */
                    }
                }

                /* molette pour faire défiler la liste */
                if (event.type == SDL_EVENT_MOUSE_WHEEL && event.wheel.windowID == id_list)
                {
                    scroll_list += event.wheel.y * 30.0f;
                }

                /*  clics dans la fenêtre TO-DO */
                if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT && event.button.windowID == id_list)
                {
                    SDL_FPoint souris = {event.button.x, event.button.y};

                    /* clic sur le bouton "Ajouter" */
                    if (SDL_PointInRectFloat(&souris, &bouton_ajouter))
                    {
                        ajouter_tache = 1;
                    }

                    /* clic dans la liste : case à cocher ou croix */
                    if (SDL_PointInRectFloat(&souris, &zone_liste))
                    {
                        int a_supprimer = -1;
                        for (int i = 0; i < nb_taches; i++)
                        {
                            float y = LISTE_Y + i * LIGNE_H + scroll_list;
                            SDL_FRect case_r = {LISTE_X + 10.0f, y + 6.0f, 28.0f, 28.0f};
                            SDL_FRect croix  = {LISTE_X + LISTE_W - 40.0f, y + 6.0f, 28.0f, 28.0f};
                            if (SDL_PointInRectFloat(&souris, &case_r))
                            {
                                taches[i].fait = !taches[i].fait;              /* coche / décoche */
                                if (taches[i].fait && !taches[i].paye)
                                {
                                    taches[i].paye = 1;                        /* récompense une seule fois */
                                    tokens += RECOMPENSE;
                                    play_sound(stream2, wav_data2, wav_len2);
                                }
                            }
                            else if (SDL_PointInRectFloat(&souris, &croix))
                            {
                                a_supprimer = i;
                            }
                        }
                        if (a_supprimer >= 0)                                  /* décaler les tâches suivantes */
                        {
                            for (int i = a_supprimer; i < nb_taches - 1; i++)
                            {
                                taches[i] = taches[i + 1];
                            }
                            nb_taches--;
                        }
                    }
                }
            }

            /* ==============================================================
             * EVENEMENTS DE LA FENETRE pomodoro
             * ============================================================== */
            if (pomme_ouvert)
            {
                pomodoro_evenement(event, SDL_GetWindowID(POMMODORO));
            }
        }

        /* ajout de la tâche (Entrée ou bouton), une seule fois par image */
        if (ajouter_tache && List_ouvert && saisie_len > 0 && nb_taches < MAX_TACHES)
        {
            SDL_strlcpy(taches[nb_taches].texte, saisie, LONGUEUR_TACHE);
            taches[nb_taches].fait = 0;
            taches[nb_taches].paye = 0;
            nb_taches++;
            saisie[0] = '\0';
            saisie_len = 0;
        }



        /*Temps : */

        Uint64 mtn = SDL_GetTicks();
        float dt = (mtn - avant)/1000.0f;
        avant = mtn;

        /* chrono du pomodoro : avance même si la fenêtre est fermée */
        int gagnes = pomodoro_maj(dt);
        if (gagnes > 0)
        {
            tokens += gagnes;
            play_sound(stream2, wav_data2, wav_len2);
        }



        /* Dessin de la page d'acceuil : */
        SDL_RenderTexture(render, Fond_Acceuil_Image, NULL, &Fond_Acceuil);
        SDL_RenderTexture(render, Icone_Shop_Image, NULL, &icone_shop);
        SDL_RenderTexture(render, icone_to_do_list_Image, NULL, &icone_list);
        SDL_RenderTexture(render, Pomodoro_icone_Image, NULL, &icone_pomodoro);
        SDL_RenderTexture(render, cpt_food_Image, NULL, &cpt_food);
        SDL_RenderTexture(render, cpt_tokens_Image, NULL, &cpt_tokens);
        SDL_SetRenderDrawColor(render, 100, 100, 200, 255);   /* couleur du texte  */
        SDL_SetRenderScale(render, 2.0f, 2.0f);               /* agrandit le texte x2 */
        SDL_snprintf(texte, sizeof(texte), " : %d", nourriture);
        SDL_RenderDebugText(render, 30.0f, 20.0f, texte);

        SDL_snprintf(texte, sizeof(texte), " : %d", tokens);
        SDL_RenderDebugText(render, 30.0f, 40.0f, texte);
        SDL_SetRenderScale(render, 1.0f, 1.0f);               /* remet l'échelle normale */

        SDL_RenderPresent(render);

        /* ==============================================================
         *  DESSIN DE LA FENETRE TO-DO (chaque image)
         * ============================================================== */
        if(List_ouvert)
        {
            /* limites du défilement : jamais plus haut que le début, ni plus bas que la fin */
            float max_scroll = (float)(nb_taches * LIGNE_H - LISTE_H);
            if (max_scroll < 0.0f) max_scroll = 0.0f;
            if (scroll_list > 0.0f) scroll_list = 0.0f;
            if (scroll_list < -max_scroll) scroll_list = -max_scroll;

            /* nombre de tâches faites (pour la bulle) */
            int nb_faites = 0;
            for (int i = 0; i < nb_taches; i++) if (taches[i].fait) nb_faites++;

            /* fond beige */
            SDL_SetRenderDrawColor(renderLIST, 235, 222, 212, 255);
            SDL_RenderClear(renderLIST);

            /* titre + tokens en haut */
            SDL_SetRenderDrawColor(renderLIST, 74, 59, 46, 255);
            dessiner_texte(renderLIST, 20.0f, 25.0f, 2.0f, "TO-DO LIST");
            SDL_SetRenderDrawColor(renderLIST, 217, 154, 30, 255);
            SDL_snprintf(texte, sizeof(texte), ": %d", tokens);
            dessiner_texte(renderLIST, 460.0f - (float)SDL_strlen(texte) * 16.0f, 25.0f, 2.0f, texte);

            /* zone de saisie */
            SDL_SetRenderDrawColor(renderLIST, 255, 250, 245, 255);
            SDL_RenderFillRect(renderLIST, &zone_saisie);
            SDL_SetRenderDrawColor(renderLIST, 74, 59, 46, 255);
            SDL_RenderRect(renderLIST, &zone_saisie);
            if (saisie_len == 0)
            {
                SDL_SetRenderDrawColor(renderLIST, 150, 140, 130, 255);
                dessiner_texte(renderLIST, 30.0f, 82.0f, 2.0f, "Nouvelle tache...");
            }
            else
            {
                char affichage[LONGUEUR_TACHE + 2];
                /* curseur clignotant : '_' pendant 500 ms, puis ' ' pendant 500 ms */
                SDL_snprintf(affichage, sizeof(affichage), "%s%s", saisie, ((SDL_GetTicks() / 500) % 2 == 0) ? "_" : " ");
                dessiner_texte(renderLIST, 30.0f, 82.0f, 2.0f, affichage);
            }

            /* bouton Ajouter */
            SDL_SetRenderDrawColor(renderLIST, 76, 175, 112, 255);
            SDL_RenderFillRect(renderLIST, &bouton_ajouter);
            SDL_SetRenderDrawColor(renderLIST, 255, 255, 255, 255);
            dessiner_texte(renderLIST, bouton_ajouter.x + 3.0f, bouton_ajouter.y + 14.0f, 1.5f, "Ajouter");

            /* liste des tâches  */
            for (int i = 0; i < nb_taches; i++)
            {
                float y = LISTE_Y + i * LIGNE_H + scroll_list;
                SDL_FRect ligne  = {LISTE_X, y, LISTE_W, 40.0f};
                SDL_FRect case_r = {LISTE_X + 10.0f, y + 6.0f, 28.0f, 28.0f};
                SDL_FRect croix  = {LISTE_X + LISTE_W - 40.0f, y + 6.0f, 28.0f, 28.0f};
                SDL_SetRenderDrawColor(renderLIST, 255, 250, 245, 255);
                SDL_RenderFillRect(renderLIST, &ligne);

                /* case : cochée = remplie en vert avec un "v" blanc, sinon contour marron */
                if (taches[i].fait)
                {
                    SDL_SetRenderDrawColor(renderLIST, 76, 175, 112, 255);
                    SDL_RenderFillRect(renderLIST, &case_r);
                    SDL_SetRenderDrawColor(renderLIST, 255, 255, 255, 255);
                    SDL_RenderLine(renderLIST, case_r.x + 6, case_r.y + 15, case_r.x + 12, case_r.y + 21);
                    SDL_RenderLine(renderLIST, case_r.x + 12, case_r.y + 21, case_r.x + 22, case_r.y + 7);
                }
                else
                {
                    SDL_SetRenderDrawColor(renderLIST, 74, 59, 46, 255);
                    SDL_RenderRect(renderLIST, &case_r);
                }

                /* texte (gris + barré si fait) */
                float tx = LISTE_X + 52.0f;
                if (taches[i].fait) SDL_SetRenderDrawColor(renderLIST,  150, 140, 130, 255);
                else                SDL_SetRenderDrawColor(renderLIST, 0, 0, 0, 255);
                dessiner_texte(renderLIST, tx, y + 10.0f, 2.0f, taches[i].texte);
                if (taches[i].fait)
                {
                    float largeur = (float)SDL_strlen(taches[i].texte) * 16.0f;   /* 8 px x échelle 2 */
                    SDL_RenderLine(renderLIST, tx, y + 20.0f, tx + largeur, y + 20.0f);
                }

                /* croix de suppression */
                SDL_SetRenderDrawColor(renderLIST, 229, 81, 63, 255);
                dessiner_texte(renderLIST, croix.x + 6.0f, y + 12.0f, 2.0f, "x");
            }
            if (nb_taches == 0)
            {
                SDL_SetRenderDrawColor(renderLIST, 150, 140, 130, 255);
                dessiner_texte(renderLIST, LISTE_X + 10.0f, LISTE_Y + 15.0f, 2.0f, "Aucune tache.");
            }

            /* lapin dessiné avec la texture de renderLIST (200 px de haut) */
            if (lapin_Image)
            {
                float lw, lh;
                SDL_GetTextureSize(lapin_Image, &lw, &lh);
                SDL_FRect lapin_r = {20.0f, 470.0f, lw * 200.0f / lh, 200.0f};
                SDL_RenderTexture(renderLIST, lapin_Image, NULL, &lapin_r);
            }

            /* icône tokens (texture propre à renderLIST) */
            if (tokens_list_Image)
            {
                float tw, th;
                SDL_GetTextureSize(tokens_list_Image, &tw, &th);
                SDL_FRect tokens_r = {380.0f, 19.0f, tw * 30.0f / th, 30.0f};
                SDL_RenderTexture(renderLIST, tokens_list_Image, NULL, &tokens_r);
            }

            /* bulle : progression + encouragement */
            SDL_SetRenderDrawColor(renderLIST, 255, 250, 245, 255);
            SDL_RenderFillRect(renderLIST, &bulle);
            SDL_SetRenderDrawColor(renderLIST, 245, 181, 192, 255);
            SDL_RenderRect(renderLIST, &bulle);
            SDL_SetRenderDrawColor(renderLIST, 74, 59, 46, 255);
            SDL_snprintf(texte, sizeof(texte), "%d/%d taches", nb_faites, nb_taches);
            dessiner_texte(renderLIST, bulle.x + 15.0f, bulle.y + 20.0f, 2.0f, texte);
            SDL_SetRenderDrawColor(renderLIST, 150, 140, 130, 255);
            if (nb_taches == 0)               dessiner_texte(renderLIST, bulle.x + 15.0f, bulle.y + 62.0f, 1.5f, "Ajoute une tache");
            else if (nb_faites == nb_taches)  dessiner_texte(renderLIST, bulle.x + 15.0f, bulle.y + 62.0f, 1.5f, "Tout est fait !");
            else                              dessiner_texte(renderLIST, bulle.x + 15.0f, bulle.y + 62.0f, 1.5f, "Courage !");

            SDL_RenderPresent(renderLIST);
        }
        /* ==============================================================
         *  DESSIN DE LA FENETRE pomodoro
         * ============================================================== */
        if (pomme_ouvert)
        {
            pomodoro_dessiner(renderPOMME, fond_window_pomodoro);
            /* icône tokens (texture propre à renderPOMME) */
            if (tokens_pomodoro_Image)
            {
                float tw, th;
                SDL_GetTextureSize(tokens_pomodoro_Image, &tw, &th);
                SDL_FRect tokens_r = {30.0f, 19.0f, tw * 30.0f / th, 30.0f};
                SDL_RenderTexture(renderPOMME, tokens_pomodoro_Image, NULL, &tokens_r);
            }
            SDL_RenderPresent(renderPOMME);
        }
    }

    /* ¤ Nettoyage : */
    SDL_DestroyAudioStream(stream1);
    SDL_free(wav_data1);
    SDL_DestroyAudioStream(stream2);
    SDL_free(wav_data2);
    SDL_DestroyTexture(Fond_Acceuil_Image);
    if(pomme_ouvert)
    {
        SDL_StopTextInput(POMMODORO);
        if (fond_window_pomodoro) { SDL_DestroyTexture(fond_window_pomodoro);
            fond_window_pomodoro = NULL;
        };
        if (tokens_pomodoro_Image) SDL_DestroyTexture(tokens_pomodoro_Image);
        SDL_DestroyRenderer(renderPOMME);
        SDL_DestroyWindow(POMMODORO);
    }
    if(List_ouvert)
    {
        /*  même nettoyage qu'à la fermeture de la fenêtre */
        SDL_StopTextInput(LIST);
        if (lapin_Image) SDL_DestroyTexture(lapin_Image);
        if (tokens_list_Image) SDL_DestroyTexture(tokens_list_Image);
        SDL_DestroyRenderer(renderLIST);
        SDL_DestroyWindow(LIST);
    }
    if(shop_ouvert)
    {
        SDL_DestroyRenderer(renderSHOP);
        SDL_DestroyWindow(SHOP);
    }
    SDL_DestroyRenderer(render);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
