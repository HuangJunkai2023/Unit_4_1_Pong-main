#include "MazeGame.h"

#include "LCD.h"
#include "MazeMap.h"
#include "Raycaster.h"

#include <math.h>
#include <stdio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define MOVE_SPEED_UNITS_PER_SEC 1.65f
#define ROTATE_SPEED_RAD_PER_SEC 1.90f

#define COLOUR_TEXT 2
#define COLOUR_HINT 8
#define COLOUR_TIMER 3
#define COLOUR_ACCENT 4

static float MazeGame_NormalizeAngle(float angle)
{
    while (angle < 0.0f) {
        angle += 2.0f * (float)M_PI;
    }

    while (angle >= 2.0f * (float)M_PI) {
        angle -= 2.0f * (float)M_PI;
    }

    return angle;
}

static void MazeGame_ResetPlayer(MazeGame_t* game)
{
    const MazeMapInfo_t* map_info = MazeMap_GetInfo();
    game->player_x = map_info->start_x;
    game->player_y = map_info->start_y;
    game->player_angle = 0.0f;
}

static void MazeGame_TryMove(MazeGame_t* game, float distance)
{
    const float new_x = game->player_x + cosf(game->player_angle) * distance;
    const float new_y = game->player_y + sinf(game->player_angle) * distance;

    if (!MazeMap_IsBlocking((int16_t)new_x, (int16_t)game->player_y)) {
        game->player_x = new_x;
    }

    if (!MazeMap_IsBlocking((int16_t)game->player_x, (int16_t)new_y)) {
        game->player_y = new_y;
    }
}

static void MazeGame_DrawTitle(void)
{
    LCD_Fill_Buffer(0);
    LCD_printString("3D", 44, 42, COLOUR_ACCENT, 4);
    LCD_printString("Ray-casting", 104, 52, 1, 2);
    LCD_printString("Maze", 46, 108, COLOUR_TEXT, 3);
    LCD_printString("press button", 42, 176, 1, 2);
    LCD_printString("to start", 72, 196, COLOUR_HINT, 2);
}

static void MazeGame_DrawWin(void)
{
    LCD_Fill_Buffer(0);
    LCD_printString("YOU WIN", 46, 56, COLOUR_TEXT, 3);
    LCD_printString("Exit found", 68, 108, 1, 2);
    LCD_printString("press button", 42, 176, 1, 2);
    LCD_printString("to restart", 58, 196, COLOUR_HINT, 2);
}

void MazeGame_Init(MazeGame_t* game)
{
    MazeMap_Init();
    Raycaster_Init();
    MazeGame_ResetPlayer(game);
    game->elapsed_ms = 0;
    game->state = MAZE_GAME_TITLE;
}

void MazeGame_Start(MazeGame_t* game)
{
    MazeGame_ResetPlayer(game);
    game->elapsed_ms = 0;
    game->state = MAZE_GAME_PLAYING;
}

void MazeGame_Update(MazeGame_t* game, UserInput input, MazeButtons_t buttons, uint32_t delta_ms)
{
    const float dt = (float)delta_ms / 1000.0f;
    float move_dir = 0.0f;
    float turn_dir = 0.0f;

    if (game->state == MAZE_GAME_TITLE) {
        if (buttons.start_pressed) {
            MazeGame_ResetPlayer(game);
            game->elapsed_ms = 0;
            game->state = MAZE_GAME_PLAYING;
        }
        return;
    }

    if (game->state == MAZE_GAME_WIN) {
        if (buttons.start_pressed) {
            MazeGame_ResetPlayer(game);
            game->elapsed_ms = 0;
            game->state = MAZE_GAME_TITLE;
        }
        return;
    }

    game->elapsed_ms += delta_ms;

    switch (input.direction) {
        case N:
            turn_dir = 1.0f;
            break;
        case S:
            turn_dir = -1.0f;
            break;
        case W:
        case NW:
        case SW:
            move_dir = 1.0f;
            break;
        case E:
        case NE:
        case SE:
            move_dir = -1.0f;
            break;
        case CENTRE:
        default:
            break;
    }

    if (turn_dir != 0.0f) {
        game->player_angle = MazeGame_NormalizeAngle(
            game->player_angle + turn_dir * input.magnitude * ROTATE_SPEED_RAD_PER_SEC * dt);
    } else if (move_dir != 0.0f) {
        MazeGame_TryMove(game, move_dir * input.magnitude * MOVE_SPEED_UNITS_PER_SEC * dt);
    }

    if (MazeMap_IsExitCell((int16_t)game->player_x, (int16_t)game->player_y)) {
        game->state = MAZE_GAME_WIN;
    }
}

void MazeGame_Draw(MazeGame_t* game)
{
    char timer_text[24];
    char angle_text[24];

    if (game->state == MAZE_GAME_TITLE) {
        MazeGame_DrawTitle();
        return;
    }

    if (game->state == MAZE_GAME_WIN) {
        MazeGame_DrawWin();
        return;
    }

    LCD_Fill_Buffer(0);
    Raycaster_DrawFrame(game->player_x, game->player_y, game->player_angle);

    snprintf(timer_text, sizeof(timer_text), "T:%02lu.%1lus",
             (unsigned long)(game->elapsed_ms / 1000U),
             (unsigned long)((game->elapsed_ms % 1000U) / 100U));
    LCD_printString(timer_text, 8, 8, COLOUR_TIMER, 1);

    snprintf(angle_text, sizeof(angle_text), "A:%03d",
             (int)(game->player_angle * 180.0f / (float)M_PI));
    LCD_printString(angle_text, 184, 8, 1, 1);
}

uint8_t MazeGame_IsFinished(MazeGame_t* game)
{
    return game->state == MAZE_GAME_WIN;
}
