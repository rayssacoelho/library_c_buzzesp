#include <stdio.h>
#include "buzzesp.h"


void app_main(void)
{
    buzz_t a = {.gpio = 14,.timer = LEDC_TIMER_0, .channel = LEDC_CHANNEL_0};
    
    esp_err_t erro = buzz_init(&a);

    if (erro != ESP_OK) {
        printf("Erro ao inicializar o buzzer: %d\n", erro);
        return;
    }

    printf("Buzzer inicializado!\n");

    erro = buzz_play_note(&a, NOTE_C, 4, 3);
    printf("frequencia %f\n", buzz_note_freq(NOTE_C, 4));

    if (erro != ESP_OK) {
        printf("Erro ao tocar a nota: %d\n", erro);
    }

    printf("Teste finalizado!\n");

}
