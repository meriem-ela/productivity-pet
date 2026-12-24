#include "dessiner_texte.h"
void dessiner_texte(SDL_Renderer *r, float x, float y, float echelle, const char *t)
{
    SDL_SetRenderScale(r, echelle, echelle);
    SDL_RenderDebugText(r, x / echelle, y / echelle, t);
    SDL_SetRenderScale(r, 1.0f, 1.0f);
}