#include "SDL3/SDL.h"
#include "SDL3/SDL_keyboard.h"
#include "SDL3/SDL_main.h"
#include "SDL3/SDL_scancode.h"
#include "SDL3/SDL_surface.h"
#include "SDL3/SDL_time.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <cmath>
#include <cwchar>
#include <initializer_list>
#include <iostream>
#include <numbers>
#include <string>

struct SDLStats {
  SDL_Window *window;
  SDL_Renderer *renderer;
  TTF_Font *font;
  int height, width, logH, logW;
};
struct Block {
  SDL_Texture *texture;
  bool broken{false};
  SDL_FRect blockSize{
      .x = 0,
      .y = 0,
      .w = 32,
      .h = 32,
  };
  SDL_FRect blockLocation{
      .x = 0,
      .y = 0,
      .w = 32,
      .h = 32,
  };
};
bool initlize(SDLStats &stats);
void Cleanup(SDLStats &stats);

int main(int argc, char **argv) {
  // intitalize game
  SDLStats state;
  if (!initlize(state)) {
    return -1;
  }
  // game data
  const bool *keys = SDL_GetKeyboardState(nullptr);
  const int spriteSize = 32;
  const int ballSpriteSize = spriteSize / 4;
  float ballRadius = 4;
  float floor = state.logH;
  float paddlex = state.logW / 2.0f;
  float paddley = floor;
  float paddleHight = 4;
  float ballx = paddlex + spriteSize / 2 - ballRadius;
  float bally = state.logH - spriteSize - paddleHight / 2 - ballRadius;

  float paddleMoveAmount = 75.0f;
  float paddleMovement;
  float ballMoveAmount = +100.0f;
  float ballMoveAngle = 0.5;

  Block blocks[8][20];
  const char *blockLocation[4] = {
      "data/graphics/redBlock.png", "data/graphics/orangeBlock.png",
      "data/graphics/yellowBlock.png", "data/graphics/greenBlock.png"};
  for (int r = 0; r <= 8; r++) {
    for (int c = 0; c <= 20; c++) {
      blocks[r][c].texture =
          IMG_LoadTexture(state.renderer, blockLocation[int(r / 2.0)]);
      SDL_SetTextureScaleMode(blocks[r][c].texture, SDL_SCALEMODE_NEAREST);
      blocks[r][c].blockLocation.x = c * 32;
      blocks[r][c].blockLocation.y = r * 16;
    }
  }
  uint64_t nowTime;
  uint64_t prevTime;
  float deltaTime = 0;

  // assets
  SDL_Texture *paddle =
      IMG_LoadTexture(state.renderer, "data/graphics/paddle.png");
  SDL_SetTextureScaleMode(paddle, SDL_SCALEMODE_NEAREST);
  SDL_Texture *ball = IMG_LoadTexture(state.renderer, "data/graphics/ball.png");
  SDL_SetTextureScaleMode(ball, SDL_SCALEMODE_NEAREST);
  // game loop
  bool ballStart{false};
  bool gameRunning{true};
  SDL_Time commputerTime;
  SDL_GetCurrentTime(&commputerTime);
  srand(commputerTime);
  bool gameOver{false};
  bool won;
  while (gameRunning) {
    nowTime = SDL_GetTicks();
    deltaTime = (nowTime - prevTime) / 1000.0f;
    prevTime = SDL_GetTicks();
    // check for events
    SDL_Event event{0};
    while (SDL_PollEvent(&event)) {

      switch (event.type) {
      case SDL_EVENT_QUIT: {
        gameRunning = false;
        break;
      }
      case SDL_EVENT_WINDOW_RESIZED: {
        state.width = event.window.data1;
        state.height = event.window.data2;
        break;
      }
      default: {
        break;
      }
      }
    }
    // move
    if (!gameOver) {
      paddleMovement = 0;

      if (keys[SDL_SCANCODE_A]) {
        paddleMovement += -paddleMoveAmount;
      }
      if (keys[SDL_SCANCODE_D]) {
        paddleMovement += paddleMoveAmount;
      }
      if (keys[SDL_SCANCODE_W]) {
        if (!ballStart) {
          ballMoveAngle += ((std::rand() % 6) - 3.0f) / 100.0f;
        }
        ballStart = true;
      }
      paddlex += (paddleMovement * deltaTime);
      if (paddlex < 0) {
        paddlex = 0;
      }
      if (paddlex + spriteSize > state.logW) {
        paddlex = state.logW - spriteSize;
      }
      if (ballStart) {
        ballx -= (std::cos(ballMoveAngle * std::numbers::pi) * ballMoveAmount) *
                 deltaTime;
        bally -= (std::sin(ballMoveAngle * std::numbers::pi) * ballMoveAmount) *
                 deltaTime;
        if (ballx < 0) {
          ballx = std::abs(ballx);
          ballMoveAngle = 1 - ballMoveAngle;
          ballMoveAngle += ((std::rand() % 2) - 1.0f) / 100.0f;
          ballMoveAngle = std::fmod(ballMoveAngle, 2);
        }
        if (ballx > (state.logW - ballSpriteSize)) {
          ballx = 2 * (state.logW - ballSpriteSize) - ballx;
          ballMoveAngle = 1 - ballMoveAngle;
          ballMoveAngle += ((std::rand() % 2) - 1.0f) / 100.0f;
          ballMoveAngle = std::fmod(ballMoveAngle, 2);
        }
        if (bally < 0) {
          bally = std::abs(bally);
          ballMoveAngle = ballMoveAngle * -1;
          ballMoveAngle += ((std::rand() % 2) - 1.0f) / 100.0f;
          ballMoveAngle = std::fmod(ballMoveAngle, 2);
        }
        if (bally > state.logH) {
          gameOver = true;
          won = false;
        }
        if (bally + ballSpriteSize >= paddley - spriteSize / 2 - 2 &&
            ballx + ballSpriteSize >= paddlex &&
            ballx <= paddlex + spriteSize &&
            bally <= paddley - spriteSize / 2 - 2) {
          if (ballx + ballSpriteSize <= paddlex + 2) {
            ballMoveAngle = ((ballMoveAngle + .25) * -1) - .25;
          }
          if (ballx >= paddlex + spriteSize - 2) {
            ballMoveAngle = ((ballMoveAngle - .25) * -1) + .25;
          } else {
            ballMoveAngle = ballMoveAngle * -1;
            ballMoveAngle += ((std::rand() % 2) - 1.0f) / 100.0f;
          }
          ballMoveAngle = std::fmod(ballMoveAngle, 2);
          bally =
              (paddley - spriteSize / 2 - 2) * 2 - (bally + 2 * ballSpriteSize);
        }
      } else {
        ballx = paddlex + spriteSize / 2 - ballRadius;
      }
      for (int r = 0; r <= 8; r++) {
        for (int c = 0; c <= 20; c++) {
          if (bally <= blocks[r][c].blockLocation.y + 18 &&
              bally + ballSpriteSize >= blocks[r][c].blockLocation.y + 14) {
            if (ballx + ballSpriteSize >= blocks[r][c].blockLocation.x &&
                ballx <= blocks[r][c].blockLocation.x + spriteSize - 10) {
              blocks[r][c].broken = true;
            }
          }
        }
      }

      SDL_FRect paddleSize{.x = 0, .y = 0, .w = spriteSize, .h = spriteSize};
      SDL_FRect paddleLocation{.x = paddlex,
                               .y = paddley - spriteSize,
                               .w = spriteSize,
                               .h = spriteSize};
      SDL_FRect ballSize{.x = ballSpriteSize + ballRadius,
                         .y = ballSpriteSize + ballRadius,
                         .w = ballSpriteSize,
                         .h = ballSpriteSize};
      SDL_FRect ballLocation{
          .x = ballx, .y = bally, .w = ballSpriteSize, .h = ballSpriteSize};

      // render to screen
      SDL_SetRenderDrawColor(state.renderer, 0, 0, 0, 255);
      SDL_RenderClear(state.renderer);

      SDL_RenderTexture(state.renderer, paddle, &paddleSize, &paddleLocation);
      SDL_RenderTexture(state.renderer, ball, &ballSize, &ballLocation);
      for (int r = 0; r <= 8; r++) {
        for (int c = 0; c <= 20; c++) {
          if (!blocks[r][c].broken) {
            SDL_RenderTexture(state.renderer, blocks[r][c].texture,
                              &blocks[r][c].blockSize,
                              &blocks[r][c].blockLocation);
          }
        }
      }
    } else {
      if (won) {
        SDL_SetRenderDrawColor(state.renderer, 50, 100, 75, 255);
        SDL_RenderClear(state.renderer);
      } else {
        SDL_SetRenderDrawColor(state.renderer, 200, 50, 50, 255);
        SDL_RenderClear(state.renderer);
      }
      if (keys[SDL_SCANCODE_RETURN]) {
        gameOver = false;
        gameRunning = true;
        ballStart = false;
        paddlex = state.logW / 2.0f;
        paddley = floor;
        paddleHight = 4;
        ballx = paddlex + spriteSize / 2 - ballRadius;
        bally = state.logH - spriteSize - paddleHight / 2 - ballRadius;
        for (int r = 0; r <= 8; r++) {
          for (int c = 0; c <= 20; c++) {
            blocks[r][c].broken = false;
          }
        }
        paddleMoveAmount = 75.0f;
        ballMoveAmount = +100.0f;
        ballMoveAngle = 0.5;
      }
    }
    SDL_RenderPresent(state.renderer);
  }
  for (int r = 0; r <= 8; r++) {
    for (int c = 0; c <= 20; c++) {
      if (!blocks[r][c].broken) {
        SDL_DestroyTexture(blocks[r][c].texture);
      }
    }
  }
  SDL_DestroyTexture(paddle);
  SDL_DestroyTexture(ball);
  Cleanup(state);
}

bool initlize(SDLStats &state) {
  bool initlized{true};
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error",
                             "Error Initilizing Video", nullptr);
    initlized = false;
  }
  // create the window
  state.width = 800;
  state.height = 800;
  state.window = SDL_CreateWindow("Breakout", state.width, state.height,
                                  SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED);
  if (!state.window) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error",
                             "Failed to make Window", nullptr);
    Cleanup(state);
  }
  // create the renderer
  state.renderer = SDL_CreateRenderer(state.window, nullptr);
  if (!state.renderer) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error",
                             "Failed to make Renderer", nullptr);
    Cleanup(state);
    initlized = false;
  }

  // state.font = TTF_Init();
  //  state.font = SDL_OpenFont(, 80)

  SDL_SetRenderDrawColor(state.renderer, 0, 0, 0, 255);
  state.logW = 640;
  state.logH = 320;

  SDL_SetRenderLogicalPresentation(state.renderer, state.logW, state.logH,
                                   SDL_LOGICAL_PRESENTATION_LETTERBOX);
  return initlized;
}

void Cleanup(SDLStats &stats) {
  SDL_DestroyRenderer(stats.renderer);
  SDL_DestroyWindow(stats.window);
  // TTF_Quit();
  SDL_Quit();
}
