#include "buzzesp.h"
#include <stdio.h>
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const float freq_notes[18] = {
    261.63, 277.18, 277.18, 293.66, 311.13, 311.13, 329.63,
    349.23, 369.99, 369.99, 392.00, 415.30, 415.30, 440.00, 
    466.16, 466.16, 493.88, 0.0
};

void delay_s (float duration_s) {

    vTaskDelay(pdMS_TO_TICKS(duration_s*1000)); 

}

esp_err_t buzz_init (buzz_t *bz){
    
    if (bz == NULL) return ESP_ERR_INVALID_ARG;

    ledc_timer_config_t buzz_timer =
      {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = bz->timer,
        .freq_hz = 440,
        .clk_cfg = LEDC_AUTO_CLK,
      };
    esp_err_t err = ledc_timer_config (&buzz_timer);
    if (err != ESP_OK)
        return err;

    ledc_channel_config_t ledc_channel =
      {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = bz->channel,
        .timer_sel = bz->timer,
        .gpio_num = bz->gpio,
        .duty = 0,
        .hpoint = 0,
      };
    err = ledc_channel_config (&ledc_channel);
    if (err != ESP_OK)
        return err;

    bz->init = true;
    return ESP_OK;

}

#define CHECK_INIT(bz) do { if ((bz) == NULL || (bz->init) != 1)   return ESP_ERR_INVALID_STATE; } while (0)


esp_err_t buzz_stop (buzz_t *bz){
    
    CHECK_INIT(bz);
    esp_err_t err = ledc_set_duty(LEDC_LOW_SPEED_MODE, bz->channel, 0);
    if (err != ESP_OK) {
        return err;
    }
    return ledc_update_duty (LEDC_LOW_SPEED_MODE, bz->channel);

}

float buzz_note_freq (note_t note, uint8_t octave) {
    
    if (note > 16 || note < 0) { 
        return 0;
    }
    float f = freq_notes[note];
    if (octave < 4) {
        for (int i = 4; i > octave; i--) {
            f = f / 2;
        }
    }
    if (octave > 4) {
        for (int j = 4; j < octave; j++) {
            f = f * 2;
        }
    }
    return f;
}

int volume_duty = 512;

/*void buzz_set_volume (buzz_t *bz, int v){
    volume_duty = 1024 * (v/100);
}*/

esp_err_t buzz_play_note (buzz_t *bz, note_t note, uint8_t octave, float duration_s) {

    CHECK_INIT(bz);
    float freq = buzz_note_freq(note, octave);
    if (freq == 0) {
        delay_s(duration_s);
        return buzz_stop(bz);
    }
    esp_err_t err = ledc_set_freq(LEDC_LOW_SPEED_MODE, bz->timer, freq);
    if (err != ESP_OK) {
        return err;
    }
    err = ledc_set_duty(LEDC_LOW_SPEED_MODE, bz->channel, 512);
    if (err != ESP_OK) {
        return err;
    }

    err = ledc_update_duty(LEDC_LOW_SPEED_MODE, bz->channel);
    if (err != ESP_OK) return err;

    delay_s(duration_s);

    return buzz_stop(bz);
}

esp_err_t buzz_play_melody (buzz_t *bz, melody_t *melody, uint32_t count) {

    CHECK_INIT(bz);
    for (uint32_t i = 0; i < count; i++) {
        esp_err_t err = buzz_play_note(bz,melody[i].note, melody[i].octave, melody[i].duration_s);
        if (err != ESP_OK){
            printf("Erro ao tocar a nota: %d\n", err);
            return err;
        }
    }
    return ESP_OK;
}
