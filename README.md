# buzzesp.c 🔊🎶

Biblioteca em C para controle de buzzers passivos utilizando o ESP32 e o framework ESP-IDF.

A biblioteca utiliza o periférico **LEDC (LED Control)** para gerar sinais PWM, permitindo reproduzir frequências, notas musicais, melodias e alertas sonoros personalizados.

## Funcionalidades

- Inicialização e finalização do buzzer.
- Reprodução de tons em frequências específicas.
- Reprodução de notas musicais em diferentes oitavas.
- Conversão de notas musicais para frequências em Hertz.
- Reprodução de melodias personalizadas.
- Geração de sequências de bipes.
- Alertas sonoros predefinidos para confirmação, sucesso e erro.
- Controle do silêncio e interrupção da reprodução.

## Requisitos

### Hardware

- ESP32.
- Buzzer passivo.
- Resistor em série de aproximadamente 100 a 330 Ω.

**Atenção:** a biblioteca foi desenvolvida para buzzer passivo. Buzzers ativos possuem oscilador interno e não permitem controlar adequadamente a frequência do som por meio do PWM.

### Software

- ESP-IDF.
- Driver LEDC.
- FreeRTOS (utilizado pelo ESP-IDF).

## Instalação

A biblioteca pode ser adicionada como um componente local de um projeto ESP-IDF.

1. Copie a pasta `buzzesp` para o diretório `components` do seu projeto.

A estrutura deverá ficar semelhante a:

```text
meu_projeto/
├── components/
│   └── buzzesp/
│       ├── CMakeLists.txt
│       ├── buzzesp.c
│       └── include/
│           └── buzzesp.h
├── main/
│   ├── CMakeLists.txt
│   └── main.c
├── CMakeLists.txt
└── sdkconfig
```

2. No arquivo `CMakeLists.txt` do componente, mantenha as dependências necessárias:

```cmake
idf_component_register(
    SRCS "buzzesp.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_ledc esp_driver_gpio
    PRIV_REQUIRES freertos
)
```

3. No arquivo `main.c`, inclua a biblioteca:

```c
#include "buzzesp.h"
```

## Conexão do hardware

Conecte o buzzer passivo a um GPIO do ESP32, utilizando um resistor em série.

Exemplo:

| Buzzer | ESP32 |
|---|---|
| Terminal positivo | GPIO configurado |
| Terminal negativo | GND |

O resistor deve ser conectado em série com o buzzer.
<img width="807" height="424" alt="Captura de tela de 2026-12-13 22-37-31" src="https://github.com/user-attachments/assets/23cfa12a-521a-4167-b37b-df2e8da3393d" />


## Como utilizar

### 1. Inicialização

Antes de utilizar as funções de reprodução, é necessário configurar e inicializar o buzzer.

```c
#include "buzzesp.h"

static buzz_t buzzer = {
    .gpio = GPIO_NUM_25,
    .timer = LEDC_TIMER_0,
    .channel = LEDC_CHANNEL_0,
    .init = false
};

void app_main(void)
{
    esp_err_t err = buzz_init(&buzzer);

    if (err == ESP_OK) {
        // Buzzer inicializado com sucesso.
    }
}
```

A estrutura `buzz_t` armazena as configurações necessárias para controlar o buzzer:

| Campo | Descrição |
|---|---|
| `gpio` | GPIO conectado ao buzzer. |
| `timer` | Timer utilizado pelo periférico LEDC. |
| `channel` | Canal LEDC utilizado. |
| `init` | Indica se o buzzer foi inicializado. |

### 2. Reprodução de uma frequência

Para reproduzir um som em uma frequência específica, utilize `buzz_play_freq()`.

```c
buzz_play_freq(&buzzer, 1000, 500);
```

Nesse exemplo, o buzzer reproduz um tom de 1000 Hz durante 500 ms.

### 3. Reprodução de notas musicais

A biblioteca possui uma enumeração `note_t` com as notas musicais:

| Constante | Nota |
|---|---|
| `NOTE_C` | Dó |
| `NOTE_CS` | Dó sustenido |
| `NOTE_DB` | Ré bemol |
| `NOTE_D` | Ré |
| `NOTE_DS` | Ré sustenido |
| `NOTE_EB` | Mi bemol |
| `NOTE_E` | Mi |
| `NOTE_F` | Fá |
| `NOTE_FS` | Fá sustenido |
| `NOTE_GB` | Sol bemol |
| `NOTE_G` | Sol |
| `NOTE_GS` | Sol sustenido |
| `NOTE_AB` | Lá bemol |
| `NOTE_A` | Lá |
| `NOTE_AS` | Lá sustenido |
| `NOTE_BB` | Si bemol |
| `NOTE_B` | Si |
| `PAUSE` | Silêncio |

Para reproduzir uma nota, utilize:

```c
buzz_play_note(&buzzer, NOTE_A, 4, 500);
```

O exemplo reproduz a nota Lá da quarta oitava durante 500 ms (440 Hz).

A biblioteca aceita oitavas de 0 a `BUZZ_MAX_OCTAVE` (8).

### 4. Conversão de notas em frequências

A função `buzz_note_freq()` permite consultar a frequência correspondente a uma nota musical sem precisar inicializar um buzzer.

```c
float freq = buzz_note_freq(NOTE_A, 4);
```

O resultado será aproximadamente 440 Hz.

A função retorna:

- Frequência correspondente à nota, em Hz.
- `0` para `PAUSE`.
- `-1` quando a nota ou a oitava informada é inválida.

### 5. Reprodução de melodias

A biblioteca permite criar melodias utilizando a estrutura `melody_t`.

Cada elemento representa uma nota, sua oitava e sua duração.

```c
melody_t musica[] = {
    {NOTE_C, 5, 300},
    {NOTE_E, 5, 300},
    {NOTE_G, 5, 500},
    {PAUSE, 0, 200},
    {NOTE_G, 5, 500}
};

buzz_play_melody(
    &buzzer,
    musica,
    sizeof(musica) / sizeof(musica[0])
);
```

A função reproduz as notas sequencialmente, inserindo um intervalo de 20 ms entre os elementos da melodia.

### 6. Reprodução de bipes

Para gerar uma sequência de bipes, utilize `buzz_beep()`.

```c
buzz_beep(&buzzer, 1000, 150, 100, 3);
```

Parâmetros:

| Parâmetro | Valor | Descrição |
|---|---:|---|
| `freq` | 1000 | Frequência em Hz. |
| `on_ms` | 150 | Duração de cada bipe em ms. |
| `off_ms` | 100 | Intervalo de silêncio em ms. |
| `times` | 3 | Quantidade de bipes. |

Nesse exemplo, serão reproduzidos três bipes de 1000 Hz.

### 7. Alertas sonoros

A biblioteca possui três alertas predefinidos:

| Função | Comportamento |
|---|---|
| `buzz_alert_ok()` | Duas notas ascendentes: Mi5 e Lá5. |
| `buzz_alert_success()` | Três notas ascendentes: Dó5, Mi5 e Sol5. |
| `buzz_alert_error()` | Três bipes graves de 300 Hz. |

Exemplo:

```c
buzz_alert_ok(&buzzer);
buzz_alert_success(&buzzer);
buzz_alert_error(&buzzer);
```

### 8. Interrupção e finalização

Para interromper imediatamente a reprodução, utilize:

```c
buzz_stop(&buzzer);
```

Para finalizar a utilização do buzzer e liberar o canal LEDC:

```c
buzz_deinit(&buzzer);
```

Após a finalização, o buzzer poderá ser inicializado novamente utilizando `buzz_init()`.

## Referência das funções

| Função | Descrição |
|---|---|
| `buzz_init()` | Inicializa o buzzer e configura o LEDC. |
| `buzz_deinit()` | Finaliza o buzzer. |
| `buzz_stop()` | Interrompe a reprodução. |
| `buzz_pause()` | Executa uma pausa silenciosa. |
| `buzz_note_freq()` | Retorna a frequência de uma nota musical. |
| `buzz_play_freq()` | Reproduz uma frequência específica. |
| `buzz_play_note()` | Reproduz uma nota musical. |
| `buzz_play_melody()` | Reproduz uma sequência de notas. |
| `buzz_beep()` | Reproduz uma sequência de bipes. |
| `buzz_alert_ok()` | Reproduz o alerta de confirmação. |
| `buzz_alert_error()` | Reproduz o alerta de erro. |
| `buzz_alert_success()` | Reproduz o alerta de sucesso. |

## Considerações importantes

- Todas as durações são expressas em milissegundos.
- As funções de reprodução são bloqueantes: a tarefa que as executa aguarda até o término do som.
- A resolução das esperas depende do tick do FreeRTOS.
- A biblioteca não é thread-safe. Não utilize o mesmo buzzer simultaneamente em diferentes tarefas.
- Buzzers que compartilham o mesmo timer LEDC também compartilham a frequência configurada. Utilize timers diferentes quando precisar reproduzir frequências independentes.
- A resolução PWM utilizada é de 13 bits, com duty cycle de 50% durante a reprodução.

## Tratamento de erros

As funções retornam valores do tipo `esp_err_t`.

| Retorno | Significado |
|---|---|
| `ESP_OK` | Operação realizada com sucesso. |
| `ESP_ERR_INVALID_ARG` | Argumento inválido. |
| `ESP_ERR_INVALID_STATE` | Buzzer não inicializado. |
| Outros erros | Erros retornados pelo driver LEDC. |

## Estrutura do projeto

```text
buzzesp/
├── CMakeLists.txt
├── buzzesp.c
└── include/
    └── buzzesp.h
```

- `buzzesp.h`: declarações públicas, estruturas, enumerações e protótipos das funções.
- `buzzesp.c`: implementação das funcionalidades da biblioteca.
- `CMakeLists.txt`: configuração e dependências do componente no ESP-IDF.

## Licença

MIT License

---

Desenvolvido por **Rayssa Coelho**.
