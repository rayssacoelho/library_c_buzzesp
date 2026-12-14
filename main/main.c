/* main.c -- Programa de exemplo da biblioteca buzzesp.
 
   Mostra todos os tipos de som que a biblioteca produz em um buzzer
   passivo ligado ao GPIO 14 (com um resistor em série): uma nota, um
   tom simples, melodias (uma escala e Jingle Bells), bipes e os
   alertas prontos.  */

#include <stdio.h>
#include "buzzesp.h"

/* Imprime uma mensagem com o nome da etapa WHAT se ERR não for
   ESP_OK.  */
static void
check (const char *what, esp_err_t err)
{
  if (err != ESP_OK)
    printf ("Erro em %s: %s\n", what, esp_err_to_name (err));
}

void 
app_main(void)
{
    /* Iniciando um buzzer de teste */
    buzz_t buzzer = {.gpio = 14,.timer = LEDC_TIMER_0, .channel = LEDC_CHANNEL_0};
    
    esp_err_t err = buzz_init(&buzzer);

    if (err != ESP_OK) 
        printf("Erro ao inicializar o buzzer: %s\n", esp_err_to_name(err));

    printf("Buzzer inicializado!\n");

    /*  TESTE DAS FUNÇÕES  */

    printf("Tocando nota A\n");
    check ("buzz_play_note", buzz_play_note (&buzzer, NOTE_A, 4, 500));
    check ("buzz_pause", buzz_pause (&buzzer, 300));

    printf("Tocando frequência 1000 Hz\n");
    check ("buzz_play_freq", buzz_play_freq (&buzzer, 1000, 500));
    check ("buzz_stop", buzz_stop (&buzzer));

    printf("Tocando bipes\n");
    check ("buzz_beep", buzz_beep (&buzzer, 2000, 100, 100, 3));
    check ("buzz_pause", buzz_pause (&buzzer, 500));
 
    printf("Tocando alerta OK\n");
    check ("buzz_alert_ok", buzz_alert_ok (&buzzer));
    check ("buzz_pause", buzz_pause (&buzzer, 500));
    printf("Tocando alerta sucesso\n");
    check ("buzz_alert_success", buzz_alert_success (&buzzer));
    check ("buzz_pause", buzz_pause (&buzzer, 500));
    printf("Tocando alerta erro\n");
    check ("buzz_alert_error", buzz_alert_error (&buzzer));
    check ("buzz_pause", buzz_pause (&buzzer, 500));

    printf("Tocando escala musical na quarta oitava \n");
    /* Uma de Dó maior na quarta oitava, e depois o Dó agudo.*/
    melody_t scale[9] = 
     {
        {NOTE_C, 4, 300},
        {NOTE_D, 4, 300},
        {NOTE_E, 4, 300},
        {NOTE_F, 4, 300},
        {NOTE_G, 4, 300},
        {NOTE_A, 4, 300},
        {NOTE_B, 4, 300},
        {NOTE_C, 5, 300},
        {PAUSE, 0, 300}
     };

    check ("buzz_play_melody", buzz_play_melody(&buzzer, scale, 9));
    check ("buzz_pause", buzz_pause (&buzzer, 2000));


    printf("Tocando Jingle Bells\n");
      /* Jingle Bells (James Lord Pierpont, 1857, domínio público), em Dó
     maior, numa versão simplificada: refrão.  */
    int QUARTER = 250;
    int HALF = 500;
    int WHOLE = 1000;
    melody_t jingle_bells[] =
    {
      /* Jingle bells, jingle bells, jingle all the way.  */
      {NOTE_E, 4, QUARTER}, {NOTE_E, 4, QUARTER}, {NOTE_E, 4, HALF},
      {NOTE_E, 4, QUARTER}, {NOTE_E, 4, QUARTER}, {NOTE_E, 4, HALF},
      {NOTE_E, 4, QUARTER}, {NOTE_G, 4, QUARTER}, {NOTE_C, 4, QUARTER},
      {NOTE_D, 4, QUARTER}, {NOTE_E, 4, WHOLE},
 
      /* Oh what fun it is to ride in a one-horse open sleigh.  */
      {NOTE_F, 4, QUARTER}, {NOTE_F, 4, QUARTER}, {NOTE_F, 4, QUARTER},
      {NOTE_F, 4, QUARTER}, {NOTE_F, 4, QUARTER}, {NOTE_E, 4, QUARTER},
      {NOTE_E, 4, QUARTER}, {NOTE_E, 4, QUARTER}, {NOTE_E, 4, QUARTER},
      {NOTE_D, 4, QUARTER}, {NOTE_D, 4, QUARTER}, {NOTE_E, 4, QUARTER},
      {NOTE_D, 4, QUARTER}, {NOTE_G, 4, HALF},
 
      /* Jingle bells, jingle bells, jingle all the way.  */
      {NOTE_E, 4, QUARTER}, {NOTE_E, 4, QUARTER}, {NOTE_E, 4, HALF},
      {NOTE_E, 4, QUARTER}, {NOTE_E, 4, QUARTER}, {NOTE_E, 4, HALF},
      {NOTE_E, 4, QUARTER}, {NOTE_G, 4, QUARTER}, {NOTE_C, 4, QUARTER},
      {NOTE_D, 4, QUARTER}, {NOTE_E, 4, WHOLE},
 
      /* Oh what fun it is to ride in a one-horse open sleigh, hey!  */
      {NOTE_F, 4, QUARTER}, {NOTE_F, 4, QUARTER}, {NOTE_F, 4, QUARTER},
      {NOTE_F, 4, QUARTER}, {NOTE_F, 4, QUARTER}, {NOTE_E, 4, QUARTER},
      {NOTE_E, 4, QUARTER}, {NOTE_E, 4, QUARTER}, {NOTE_E, 4, QUARTER},
      {NOTE_G, 4, QUARTER}, {NOTE_G, 4, QUARTER}, {NOTE_F, 4, QUARTER},
      {NOTE_D, 4, QUARTER}, {NOTE_C, 4, WHOLE}
    };
    check ("buzz_play_melody (Jingle Bells)",
         buzz_play_melody (&buzzer, jingle_bells,
                           sizeof jingle_bells / sizeof jingle_bells[0]));

    check ("buzz_deinit", buzz_deinit (&buzzer));

    printf("Teste finalizado!\n");

}
