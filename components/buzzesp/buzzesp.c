#include "buzzesp.h"
#include <stdio.h>
#include <stddef.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


static const float freq_notes[18] = {
    261.63, 277.18, 277.18, 293.66, 311.13, 311.13, 329.63,
    349.23, 369.99, 369.99, 392.00, 415.30, 415.30, 440.00, 
    466.16, 466.16, 493.88, 0.0
};

void delay_ms (uint32_t duration_ms) 
{
    TickType_t ticks = pdMS_TO_TICKS (duration_ms);
    if (ticks == 0)
        ticks = 1;
    vTaskDelay (ticks);
}

esp_err_t buzz_init (buzz_t *bz){
    
    if (bz == NULL) return ESP_ERR_INVALID_ARG;

    ledc_timer_config_t buzz_timer =
      {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_13_BIT,
        .timer_num = bz->timer,
        .freq_hz = 440,
        .clk_cfg = LEDC_APB_CLK,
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

esp_err_t buzz_deinit (buzz_t *bz)
{
    CHECK_INIT(bz);
    esp_err_t err = ledc_stop(LEDC_LOW_SPEED_MODE, bz->channel, 0);
    bz->init = false;
    return err;
}

esp_err_t buzz_stop (buzz_t *bz)
{    
    CHECK_INIT(bz);
    esp_err_t err = ledc_set_duty(LEDC_LOW_SPEED_MODE, bz->channel, 0);
    if (err != ESP_OK) 
        return err;
    
    return ledc_update_duty (LEDC_LOW_SPEED_MODE, bz->channel);
}

esp_err_t buzz_pause (buzz_t *bz, uint32_t duration_ms)
{
    delay_ms(duration_ms);
    return buzz_stop(bz);
}

float buzz_note_freq (note_t note, uint8_t octave) 
{
    if (note == PAUSE)
        return 0;
    
    if (note > PAUSE || octave > BUZZ_MAX_OCTAVE)
        return -1;

    return ldexpf(freq_notes[note], octave - 4);
}

esp_err_t buzz_play_freq (buzz_t *bz, float freq, uint32_t duration_ms)
{
    CHECK_INIT(bz);

    if (freq < 0)
        return ESP_ERR_INVALID_ARG;

    if (freq == 0) 
     {
        delay_ms(duration_ms);
        return buzz_stop(bz);
     }

    esp_err_t err = ledc_set_freq(LEDC_LOW_SPEED_MODE, bz->timer, lroundf (freq));

    if (err != ESP_OK)
        return err;

    err = ledc_set_duty(LEDC_LOW_SPEED_MODE, bz->channel, 4096);
    if (err != ESP_OK) 
        return err;

    err = ledc_update_duty(LEDC_LOW_SPEED_MODE, bz->channel);
    if (err != ESP_OK) return err;

    delay_ms(duration_ms);

    return buzz_stop(bz);
}

esp_err_t buzz_play_note (buzz_t *bz, note_t note, uint8_t octave, uint32_t duration_ms) 
{
    CHECK_INIT(bz);
    float freq = buzz_note_freq(note, octave);
    if (freq < 0) 
        return ESP_ERR_INVALID_ARG;

    return buzz_play_freq(bz, freq, duration_ms);
}

esp_err_t buzz_play_melody (buzz_t *bz, melody_t *melody, uint32_t count) {

    CHECK_INIT(bz);
    for (uint32_t i = 0; i < count; i++) 
     {
        esp_err_t err = buzz_play_note(bz,melody[i].note, melody[i].octave, melody[i].duration_ms);
        if (err != ESP_OK)
            return err;
        vTaskDelay(pdMS_TO_TICKS(20));
     }

    return ESP_OK;
}

esp_err_t buzz_beep (buzz_t *bz, float freq, uint32_t on_s, uint32_t off_s, uint8_t times)
{
    CHECK_INIT(bz);
    for (int i = 0; i < times; i++)
    {
        esp_err_t err = buzz_play_freq(bz, freq, on_s);
        if (err != ESP_OK)
            return err;
        err = buzz_pause(bz, off_s);
        if (err != ESP_OK)
            return err; 
    }
        return buzz_stop(bz);
}

esp_err_t buzz_alert_ok(buzz_t *bz)
{
    esp_err_t err = buzz_play_note(bz, NOTE_E, 5, 90);
    if (err != ESP_OK) 
        return err;
    return buzz_play_note(bz, NOTE_A, 5, 160);
}

esp_err_t buzz_alert_sucess(buzz_t *bz)
{
    esp_err_t err = buzz_play_freq(bz, 523, 100);
    if (err != ESP_OK)
        return err;
    err = buzz_play_freq(bz, 659, 100);
    if (err != ESP_OK)
        return err;
    err = buzz_play_freq(bz, 784, 100);
    if (err != ESP_OK)
        return err;
        
    return buzz_stop(bz);
}

esp_err_t buzz_alert_error(buzz_t *bz)
{
    return buzz_beep(bz, 300, 150, 80, 3);
}
