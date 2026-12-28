#pragma once
#include "platform/display.h"
#include <SDL.h>

bool loadFont();
void configureRetina(lv_disp_drv_t* driver);
bool resizeCanvas(SDL_Renderer* renderer);
void presentCanvas(SDL_Renderer* renderer);
void releaseCanvas();
