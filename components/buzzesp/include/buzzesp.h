/* buzzesp.h -- Biblioteca de buzzer para o ESP32 (ESP-IDF, driver LEDC).
 
   Toca tons simples, notas musicais, melodias e alertas prontos em um
   buzzer passivo.  O som é uma onda quadrada com duty de 50%, gerada
   pelo periférico LEDC (PWM).
 
   Hardware:
   - Use um buzzer passivo.  Um buzzer ativo tem oscilador próprio e
     toca sempre o mesmo tom, qualquer que seja a frequência.
   - Ligue o buzzer entre um GPIO e o GND, com um resistor de cerca de
     100 a 330 ohms em série.  Sem ele, o buzzer pode puxar mais
     corrente do que o pino fornece, e a placa reinicia.
 
   Regras gerais (valem para todas as funções abaixo):
   - Toda função que produz som bloqueia a tarefa que a chamou até o
     som terminar.
   - As durações são em milissegundos.  A resolução é de um tick do
     FreeRTOS (10 ms quando CONFIG_FREERTOS_HZ vale 100); durações
     menores são arredondadas para um tick.
   - Toda função devolve ESP_OK em caso de sucesso.  Um buzzer que não
     passou por buzz_init dá ESP_ERR_INVALID_STATE, um argumento
     inválido dá ESP_ERR_INVALID_ARG, e um erro do driver LEDC é
     repassado sem alteração.
   - As funções não são thread-safe: não use o mesmo buzzer em duas
     tarefas ao mesmo tempo.
   - Buzzers que dividem um timer do LEDC dividem também a frequência.
     Dê um timer a cada buzzer se eles precisarem tocar tons
     diferentes.  */

#ifndef BUZZESP_H
#define BUZZESP_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/ledc.h"

/* Descritor de um buzzer.  Quem usa preenche GPIO, TIMER e CHANNEL e
   passa a estrutura para buzz_init, que preenche INIT.  Comece com a
   estrutura zerada, para que INIT seja falso.
 
   gpio     Pino de saída ao qual o buzzer está ligado.
   timer    Timer do LEDC que gera a frequência.
   channel  Canal do LEDC que comanda o pino.
   init     Verdadeiro depois de um buzz_init bem-sucedido e falso de
            novo depois de buzz_deinit.  Não altere à mão.  */
typedef struct 
{
    gpio_num_t     gpio;
    ledc_timer_t   timer;
    ledc_channel_t channel;
    bool           init;
} buzz_t;

/* Notas musicais de uma oitava, mais PAUSE (silêncio).  O sufixo S
   indica sustenido e B indica bemol, então NOTE_CS e NOTE_DB são o
   mesmo som.  A oitava é informada à parte; veja buzz_note_freq.  */
typedef enum 
{
    NOTE_C, NOTE_CS, NOTE_DB, NOTE_D, NOTE_DS, NOTE_EB, NOTE_E,
    NOTE_F, NOTE_FS, NOTE_GB, NOTE_G, NOTE_GS, NOTE_AB, NOTE_A,
    NOTE_AS, NOTE_BB, NOTE_B, PAUSE
} note_t;

/* Maior oitava aceita pela biblioteca.  As oitavas vão de 0 a
   BUZZ_MAX_OCTAVE, e a oitava 4 contém o Lá(A) de 440 Hz.  */
enum 
{
    BUZZ_MAX_OCTAVE = 8
};

/* Um elemento de uma melodia: NOTE tocada na OCTAVE por DURATION_MS
   milissegundos.  Em uma PAUSE, a oitava é ignorada.  */
typedef struct 
{
    note_t note;
    uint8_t octave;
    float duration_ms;
} melody_t;

/* Configura o timer e o canal do LEDC de BZ (resolução de 13 bits,
   clock APB) e marca o buzzer como inicializado.  O buzzer começa em
   silêncio.  Devolve ESP_ERR_INVALID_ARG se BZ for NULL.  */
esp_err_t buzz_init (buzz_t * bz);

/* Libera BZ: para o canal do LEDC e marca o buzzer como não
   inicializado.  Ele pode ser inicializado de novo com buzz_init.  */
esp_err_t buzzdeinit(buzz_t *bz);

/* Silencia BZ imediatamente.  As funções de som já fazem isso ao
   terminar, então só é preciso para interromper um som.  */
esp_err_t buzz_stop (buzz_t *bz);

/* Fica em silêncio por DURATION_MS milissegundos e depois retorna.  */
esp_err_t buzz_pause (buzz_t *bz, uint32_t duration_ms);

/* Devolve a frequência, em Hz, de NOTE na OCTAVE.  O resultado é 0
   para PAUSE e -1 se NOTE ou OCTAVE for inválida (OCTAVE acima de
   BUZZ_MAX_OCTAVE).  Cada oitava dobra a frequência da anterior.
   Esta função não mexe no hardware, então pode ser usada sem
   buzzer.  */
float buzz_note_freq (note_t note, uint8_t octave);

/* Toca um tom de FREQ Hz por DURATION_MS milissegundos.  Uma FREQ
   igual a 0 é silêncio.  Devolve ESP_ERR_INVALID_ARG se FREQ for
   negativa.  O driver LEDC recusa frequências fora da sua faixa
   (cerca de 10 Hz a 9,7 kHz com a resolução usada aqui), e o erro é
   devolvido.  Lembre que um buzzer rende pouco abaixo de algumas
   centenas de Hz.  */
esp_err_t buzz_play_freq (buzz_t *bz, float freq, uint32_t duration_ms);

/* Toca NOTE na OCTAVE por DURATION_MS milissegundos.  Uma PAUSE só
   espera.  Devolve ESP_ERR_INVALID_ARG se NOTE ou OCTAVE for
   inválida.  */
esp_err_t buzz_play_note (buzz_t *bz, note_t note, uint8_t octave, uint32_t duration_ms);

/* Toca os COUNT elementos de MELODY, um depois do outro, com um
   silêncio curto entre as notas, para que notas repetidas possam ser
   ouvidas separadas.  Para no primeiro erro e o devolve.  Devolve
   ESP_ERR_INVALID_ARG se MELODY for NULL.  */
esp_err_t buzz_play_melody (buzz_t *bz, melody_t *melody, uint32_t count);

/* Toca TIMES bipes de FREQ Hz.  Cada bipe dura ON_MS milissegundos e
   é seguido de OFF_MS milissegundos de silêncio.  */
esp_err_t buzz_beep (buzz_t *bz, float freq, uint32_t on_s, uint32_t off_s, uint8_t times);

/* Alertas prontos.  Cada um toca um som fixo.
 
   buzz_alert_ok       Duas notas curtas ascendentes (Mi5, Lá5).
   buzz_alert_success  Três notas ascendentes (Dó5, Mi5, Sol5).
   buzz_alert_error    Três bipes graves de 300 Hz.  */
   
esp_err_t buzz_alert_ok (buzz_t *bz);

esp_err_t buzz_alert_error(buzz_t *bz);

esp_err_t buzz_alert_success(buzz_t *bz);

#endif /* not BUZZESP_H */