#define SDL_MAIN_USE_CALLBACKS 1
#define _USE_MATH_DEFINES

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <new>
#include "game.h"

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[]) {
    (void)argc; (void)argv;

    if (!SDL_SetAppMetadata("TopDown Game", "1.0", "com.dev.topdown"))
        return SDL_APP_FAILURE;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
        return SDL_APP_FAILURE;

    Game *game = new (std::nothrow) Game();
    if (!game) return SDL_APP_FAILURE;
    *appstate = game;

    return game_init(game);
}

SDL_AppResult SDL_AppIterate(void *appstate) {
    Game *g = (Game *)appstate;
    game_update(g);
    game_render(g);
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
    Game *game = (Game *)appstate;
    return game_handle_event(game, event);
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    (void)result;
    if (appstate) {
        Game *game = (Game *)appstate;
        game_destroy(game);
        delete game;
    }
}
