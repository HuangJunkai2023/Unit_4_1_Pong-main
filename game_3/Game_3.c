#include "Game_3.h"
#include "LCD.h"
#include "stm32l4xx_hal.h"

extern ST7789V2_cfg_t cfg0;

#define GAME3_FRAME_TIME_MS 50

static uint8_t Game3_IsExitPressed(void)
{
    return (uint8_t)(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_7) == GPIO_PIN_RESET);
}

MenuState Game3_Run(void)
{
    while (1) {
        uint32_t frame_start = HAL_GetTick();

        if (Game3_IsExitPressed()) {
            return MENU_STATE_HOME;
        }

        LCD_Fill_Buffer(0);
        LCD_printString("GAME 3", 60, 10, 1, 3);
        LCD_printString("Placeholder", 48, 110, 1, 2);
        LCD_printString("Press BACK to", 34, 220, 1, 1);
        LCD_printString("Return to Menu", 40, 235, 1, 1);
        LCD_Refresh(&cfg0);

        {
            uint32_t frame_time = HAL_GetTick() - frame_start;
            if (frame_time < GAME3_FRAME_TIME_MS) {
                HAL_Delay(GAME3_FRAME_TIME_MS - frame_time);
            }
        }
    }
}
