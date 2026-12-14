/* buzzesp.c -- Biblioteca de buzzer para o ESP32 (ESP-IDF, driver LEDC).
 
   Implementação das funções declaradas em buzzesp.h.  As regras
   gerais (bloqueio, unidades, códigos de erro) estão naquele
   arquivo.  */

#include "buzzesp.h"
#include <stddef.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* Frequência, em Hz, de cada nota da quarta oitava, indexada por
   note_t.  A última entrada é a pausa, que não tem frequência.  */
static const float freq_notes[18] = 
{
    261.63, 277.18, 277.18, 293.66, 311.13, 311.13, 329.63,
    349.23, 369.99, 369.99, 392.00, 415.30, 415.30, 440.00, 
    466.16, 466.16, 493.88, 0.0
};

/* DUTY_HALF é o duty de um tom: metade da faixa de 13 bits (8192),
   o que dá uma onda quadrada com duty de 50%.  NOTE_GAP_MS é o
   silêncio que buzz_play_melody deixa depois de cada nota.  */
enum 
{
    DUTY_HALF = 4096,
    NOTE_GAP_MS = 20
};

/* Retorna da função que a chamou com ESP_ERR_INVALID_STATE se BZ for
   NULL ou não tiver sido inicializado com buzz_init.  */
#define CHECK_INIT(bz)                                          \
  do                                                            \
    {                                                           \
      if ((bz) == NULL || (bz)->init != 1)                      \
        return ESP_ERR_INVALID_STATE;                           \
    }                                                           \
  while (0)
 

/* Bloqueia a tarefa que a chamou por DURATION_MS milissegundos.  A
   resolução é de um tick do FreeRTOS; uma espera menor é arredondada
   para um tick, para que sons muito curtos ainda sejam ouvidos.  */
static void 
delay_ms (uint32_t duration_ms) 
{
    TickType_t ticks = pdMS_TO_TICKS (duration_ms);
    if (ticks == 0)
        ticks = 1;
    vTaskDelay (ticks);
}

/* Configura o timer e o canal do LEDC de BZ, usando o GPIO, o timer e
   o canal guardados nele, e marca BZ como inicializado.  O timer tem
   resolução de 13 bits, o que permite frequências de cerca de 10 Hz a
   9,7 kHz, e começa em 440 Hz; o duty é 0, então o buzzer fica em
   silêncio.  Devolve ESP_OK em caso de sucesso, ESP_ERR_INVALID_ARG
   se BZ for NULL, ou o erro informado pelo driver LEDC.  */
esp_err_t 
buzz_init (buzz_t *bz)
{    
    if (bz == NULL) 
        return ESP_ERR_INVALID_ARG;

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

/* Para o canal do LEDC de BZ, deixando o pino em nível baixo, e marca
   BZ como não inicializado.  Devolve ESP_OK em caso de sucesso,
   ESP_ERR_INVALID_STATE se BZ não estiver inicializado, ou o erro
   informado pelo driver LEDC. */
esp_err_t 
buzz_deinit (buzz_t *bz)
{
    CHECK_INIT(bz);
    esp_err_t err = ledc_stop(LEDC_LOW_SPEED_MODE, bz->channel, 0);
    bz->init = false;
    return err;
}

/* Silencia BZ colocando o duty em zero.  Devolve ESP_OK em caso de
   sucesso, ESP_ERR_INVALID_STATE se BZ não estiver inicializado, ou
   o erro informado pelo driver LEDC.  */
esp_err_t 
buzz_stop (buzz_t *bz)
{    
    CHECK_INIT(bz);
    esp_err_t err = ledc_set_duty(LEDC_LOW_SPEED_MODE, bz->channel, 0);
    if (err != ESP_OK) 
        return err;
    
    return ledc_update_duty (LEDC_LOW_SPEED_MODE, bz->channel);
}

/* Mantém BZ em silêncio por DURATION_MS milissegundos, bloqueando a
   tarefa que a chamou.  Devolve ESP_OK em caso de sucesso,
   ESP_ERR_INVALID_STATE se BZ não estiver inicializado, ou o erro
   informado pelo driver LEDC.  */
esp_err_t 
buzz_pause (buzz_t *bz, uint32_t duration_ms)
{
    delay_ms(duration_ms);
    return buzz_stop(bz);
}

/* Devolve a frequência, em Hz, de NOTE na OCTAVE dada.  A tabela
   guarda a quarta oitava; cada oitava abaixo divide a frequência por
   dois e cada oitava acima a multiplica por dois, o que ldexpf
   calcula como o valor da tabela vezes 2 elevado a OCTAVE - 4.
   Devolve 0 para PAUSE e -1 se NOTE ou OCTAVE for inválida.  */
float 
buzz_note_freq (note_t note, uint8_t octave) 
{
    if (note == PAUSE)
        return 0;
    
    if (note > PAUSE || octave > BUZZ_MAX_OCTAVE)
        return -1;

    return ldexpf(freq_notes[note], octave - 4);
}

/* Toca um tom de FREQ Hz em BZ por DURATION_MS milissegundos,
   bloqueando a tarefa que a chamou, e depois silencia o buzzer.  Uma
   FREQ igual a 0 só espera.  O driver LEDC recebe uma frequência
   inteira, então FREQ é arredondada para o Hz mais próximo.  Devolve
   ESP_OK em caso de sucesso, ESP_ERR_INVALID_STATE se BZ não estiver
   inicializado, ESP_ERR_INVALID_ARG se FREQ for negativa, ou o erro
   informado pelo driver LEDC (por exemplo, uma frequência que ele não
   consegue gerar).  */
esp_err_t 
buzz_play_freq (buzz_t *bz, float freq, uint32_t duration_ms)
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

    err = ledc_set_duty(LEDC_LOW_SPEED_MODE, bz->channel, DUTY_HALF);
    if (err != ESP_OK) 
        return err;

    err = ledc_update_duty(LEDC_LOW_SPEED_MODE, bz->channel);
    if (err != ESP_OK) return err;

    delay_ms(duration_ms);

    return buzz_stop(bz);
}

/* Toca NOTE na OCTAVE em BZ por DURATION_MS milissegundos.  Uma PAUSE
   só espera.  Devolve ESP_ERR_INVALID_STATE se BZ não estiver
   inicializado, ESP_ERR_INVALID_ARG se NOTE ou OCTAVE for inválida;
   caso contrário, o resultado de buzz_play_freq.  */
esp_err_t 
buzz_play_note (buzz_t *bz, note_t note, uint8_t octave, uint32_t duration_ms) 
{
    CHECK_INIT(bz);
    float freq = buzz_note_freq(note, octave);
    if (freq < 0) 
        return ESP_ERR_INVALID_ARG;

    return buzz_play_freq(bz, freq, duration_ms);
}

/* Toca os COUNT elementos de MELODY em BZ, um depois do outro, com
   NOTE_GAP_MS milissegundos de silêncio depois de cada um.  Para no
   primeiro erro e o devolve; devolve ESP_OK se todas as notas foram
   tocadas.  Devolve ESP_ERR_INVALID_ARG se MELODY for NULL.  */
esp_err_t 
buzz_play_melody (buzz_t *bz, melody_t *melody, uint32_t count) 
{
    CHECK_INIT(bz);
    for (uint32_t i = 0; i < count; i++) 
     {
        esp_err_t err = buzz_play_note(bz,melody[i].note, melody[i].octave, melody[i].duration_ms);
        if (err != ESP_OK)
            return err;
        vTaskDelay(pdMS_TO_TICKS(NOTE_GAP_MS));
     }

    return ESP_OK;
}

/* Toca TIMES bipes de FREQ Hz em BZ.  Cada bipe dura ON_MS
   milissegundos e é seguido de OFF_MS milissegundos de silêncio.
   Para no primeiro erro e o devolve.  Com TIMES igual a 0, só
   silencia o buzzer.  */
esp_err_t 
buzz_beep (buzz_t *bz, float freq, uint32_t on_ms, uint32_t off_ms, uint8_t times)
{
    CHECK_INIT(bz);

    for (int i = 0; i < times; i++)
    {
        esp_err_t err = buzz_play_freq(bz, freq, on_ms);
        if (err != ESP_OK)
            return err;
        err = buzz_pause(bz, off_ms);
        if (err != ESP_OK)
            return err; 
    }
        return buzz_stop(bz);
}

/* Alerta "ok": Mi5 por 90 ms e depois Lá5 por 160 ms.  Devolve ESP_OK
   ou o primeiro erro.  */
esp_err_t 
buzz_alert_ok(buzz_t *bz)
{
    esp_err_t err = buzz_play_note(bz, NOTE_E, 5, 90);
    if (err != ESP_OK) 
        return err;

    return buzz_play_note(bz, NOTE_A, 5, 160);
}

/* Alerta "sucesso": um acorde de Dó maior ascendente, tocado como três
   tons de 100 ms, Dó5 (523 Hz), Mi5 (659 Hz) e Sol5 (784 Hz).  Devolve
   ESP_OK ou o primeiro erro.  */
esp_err_t 
buzz_alert_success(buzz_t *bz)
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

/* Alerta "erro": três bipes de 300 Hz, cada um com 150 ms e 80 ms de
   silêncio depois.  Devolve ESP_OK ou o primeiro erro.  */
esp_err_t 
buzz_alert_error(buzz_t *bz)
{
    return buzz_beep(bz, 300, 150, 80, 3);
}
