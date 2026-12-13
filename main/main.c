#include <stdio.h>
#include "buzzesp.h"


void app_main(void)
{
    buzz_t a = {.gpio = 14,.timer = LEDC_TIMER_0, .channel = LEDC_CHANNEL_0};
    
    esp_err_t err = buzz_init(&a);

    if (err != ESP_OK) {
        printf("Erro ao inicializar o buzzer: %d\n", err);
        return;
    }

    printf("Buzzer inicializado!\n");

    melody_t scale[8] = {
        {NOTE_C, 8, 1},
        {NOTE_D, 1, 1},
        {NOTE_E, 2, 1},
        {NOTE_F, 3, 1},
        {NOTE_G, 4, 1},
        {NOTE_A, 5, 1},
        {NOTE_B, 0, 1},
        {PAUSE, 0, 10}
    };

    //erro = buzz_play_melody(&a, escala, 8);
    err = buzz_beep(&a, 300, 1.5, 0.8, 5);
    if (err != ESP_OK) {
        printf("Erro ao tocar a nota: %d\n", err);
    }  
    
    printf("Teste finalizado!\n");

}
