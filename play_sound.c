#include "stdio.h"
#include <SDL3/SDL.h>
void play_sound(SDL_AudioStream *stream, const Uint8 *data, Uint32 len)
{
    SDL_ClearAudioStream(stream);
    SDL_PutAudioStreamData(stream, data, (int)len);
}