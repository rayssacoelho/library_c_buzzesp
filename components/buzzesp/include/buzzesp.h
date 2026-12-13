#ifndef BUZZESP_H
#define BUZZESP_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/ledc.h"

typedef struct {
    gpio_num_t     gpio;
    ledc_timer_t   timer;
    ledc_channel_t channel;
    bool           init;
} buzz_t;

typedef enum {
    NOTE_C, NOTE_CS, NOTE_DB, NOTE_D, NOTE_DS, NOTE_EB, NOTE_E,
    NOTE_F, NOTE_FS, NOTE_GB, NOTE_G, NOTE_GS, NOTE_AB, NOTE_A,
    NOTE_AS, NOTE_BB, NOTE_B, PAUSE
} note_t;

enum {
    BUZZ_MAX_OCTAVE = 8
};

typedef struct {
    note_t note;
    uint8_t octave;
    float duration_ms;
} melody_t;

esp_err_t buzz_init (buzz_t * bz);

esp_err_t buzz_stop (buzz_t *bz);

esp_err_t buzz_pause (buzz_t *bz, uint32_t duration_s);

float buzz_note_freq (note_t note, uint8_t octave);

esp_err_t buzz_play_freq (buzz_t *bz, float freq, uint32_t duration_s);

esp_err_t buzz_play_note (buzz_t *bz, note_t note, uint8_t octave, uint32_t duration_s);

esp_err_t buzz_play_melody (buzz_t *bz, melody_t *melody, uint32_t count);

esp_err_t buzz_beep (buzz_t *bz, float freq, uint32_t on_s, uint32_t off_s, uint8_t times);

esp_err_t buzz_alert_ok (buzz_t *bz);

esp_err_t buzz_alert_error(buzz_t *bz);

esp_err_t buzz_alert_sucess(buzz_t *bz);

#endif /* not BUZZESP_H */