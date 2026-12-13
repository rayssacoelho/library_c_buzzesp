#include <stdint.h>
#include <stddef.h>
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

static const float freq_notes[18] = {
    261.63, 277.18, 277.18, 293.66, 311.13, 311.13, 329.63,
    349.23, 369.99, 369.99, 392.00, 415.30, 415.30, 440.00, 
    466.16, 466.16, 493.88, 0.0
};

typedef struct {
    note_t n;
    uint8_t oitave;
    float duration_s;
} melody_t;

esp_err_t buzz_init (buzz_t * bz);

esp_err_t buzz_stop (buzz_t *bz);

float buzz_note_freq (note_t note, uint8_t oitave);

esp_err_t buzz_play_note (buzz_t *bz, note_t note, uint8_t oitave, float duration_s);

esp_err_t buzz_play_melody (buzz_t *bz, melody_t *m, uint32_t quant);


