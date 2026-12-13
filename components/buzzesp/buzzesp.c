#include "buzzesp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"



void delay_ms (float duration_s) {

    vTaskDelay(pdMS_TO_TICKS(duration_s*1000)); 

}

esp_err_t buzz_init (buzz_t *bz){
    
    if (bz == NULL) return ESP_ERR_INVALID_ARG;

    ledc_timer_config_t buzz_timer = {
        .speed_mode       = LEDC_LOW_SPEED_MODE,
        .duty_resolution  = LEDC_TIMER_10_BIT,
        .timer_num        = bz->timer,
        .freq_hz          = 440, 
        .clk_cfg          = LEDC_USE_APB_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&buzz_timer));

    
    ledc_channel_config_t ledc_channel = {
        .speed_mode     = LEDC_LOW_SPEED_MODE,
        .channel        = bz->channel,
        .timer_sel      = bz->timer,
        .gpio_num       = bz->gpio,
        .duty           = 0,
        .hpoint         = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));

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

float buzz_note_freq (note_t note, uint8_t oitave) {
    
    if (note > 16 || note < 0) { 
        return 0;
    }
    float f = freq_notes[note];
    if (oitave < 4) {
        for (int i = 4; i > oitave; i--) {
            f = f / 2;
        }
    }
    if (oitave > 4) {
        for (int j = 4; j < oitave; j++) {
            f = f * 2;
        }
    }
    return f;
}

int volume_duty = 512;

/*void buzz_set_volume (buzz_t *bz, int v){
    volume_duty = 1024 * (v/100);
}*/

esp_err_t buzz_play_note (buzz_t *bz, note_t note, uint8_t oitave, float duration_s) {

    CHECK_INIT(bz);
    float freq = buzz_note_freq(note, oitave);
    if (freq == 0) {
        delay_ms(duration_s);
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

    delay_ms(duration_s);

    return buzz_stop(bz);
}

esp_err_t buzz_play_melody (buzz_t *bz, melody_t *m, uint32_t quant) {

    CHECK_INIT(bz);
    for (uint32_t i = 0; i < quant; i++) {
        esp_err_t err = buzz_play_note(bz,m[i].n, m[i].oitave, m[i].duration_s);
        if (err != ESP_OK){
            printf("Erro ao tocar a nota: %d\n", err);
            return err;
        }
    }
    return ESP_OK;
}
