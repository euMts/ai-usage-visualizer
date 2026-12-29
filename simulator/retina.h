#pragma once
#include "platform/display.h"
#include <SDL.h>

bool loadFont();
void configureRetina(lv_disp_drv_t* driver);
bool resizeCanvas(SDL_Renderer* renderer);
// Brightness goes from 0, for a dark screen, to 100.
void presentCanvas(SDL_Renderer* renderer, int brightness);
void releaseCanvas();
