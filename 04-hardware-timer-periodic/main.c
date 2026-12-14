// Se inlcuyen las librerias necesarias para el manejo de FreeRTOS y perifericos del ESP32
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <assert.h>
#include <stdbool.h>
#include "driver/timer_types_legacy.h"
#include "hal/gpio_types.h"
#include "soc/gpio_num.h"
#include "driver/gpio.h"
#include "driver/timer.h"

// Se definen los macros para el calculo de la frecuencia de conteo del temporizador
#define TIMER_BASE_CLK (80*1000*1000)  // Frecuencia base del timer: 80 MHz
#define TIMER_DIVIDER 320               // Valor de division: divide la frecuencia base
#define TIMER_SCALE (TIMER_BASE_CLK/TIMER_DIVIDER)  // Frecuencia de conteo final del timer
#define ALARM_SEG 3                    // Tiempo de alarma en segundos

// Se define el pin GPIO que controla el LED
#define LED GPIO_NUM_2

// Se crea la ariable para llevar el estado actual del LED encendido o apagado
static bool estado_led = false;

// Se define el grupo e indice del timer a utilizar
timer_group_t timer_gpo = 0;
timer_idx_t timer_ind = 0;

// Se declaran las funciones auxiliares
void puertos_config(void);
void tempo_config(void);

// Se crea la función de callback de la interrupcion del timer
static bool timer_gp_isr_cb(void* arg);

// Se define la estructura de configuracion del timer
timer_config_t timer_config = {
    .divider = TIMER_DIVIDER,              // Division de frecuencia
    .counter_dir = TIMER_COUNT_UP,         // El contador cuenta hacia arriba
    .counter_en = TIMER_PAUSE,             // El contador empieza en pausa
    .alarm_en = TIMER_ALARM_EN,            // Se habilita la alarma
    .auto_reload = true                    // Auto-recarga activada para repetir el conteo
};

// Funcion principal de la aplicacion o tarea principal de FreeRTOS
void app_main(void)
{
    puertos_config();      // Configura el GPIO para el LED
    tempo_config();        // Configura el timer
    timer_start(timer_gpo, timer_ind);  // Inicia el conteo del timer
    
    // Bucle infinito para que el sistema permanezca activo
    while (true) {
        vTaskDelay(100 / portTICK_PERIOD_MS);  // Espera de 100 ms
    }
}

// Se crea la funcion de callback que se ejecuta en cada interrupcion del timer
static bool timer_gp_isr_cb(void* arg) {
    estado_led = !estado_led;  // Cambia el estado del LED 
    gpio_set_level(GPIO_NUM_2, estado_led);  // Actualiza el estado del pin GPIO
    return true;  // Indica que la interrupcion fue manejada correctamente
}

// Funcion para configurar el GPIO del LED
void puertos_config(void) {
    gpio_set_direction(LED, GPIO_MODE_OUTPUT);  // Configura el pin como salida
    gpio_set_level(LED, true);                  // Inicializa el LED encendido
}

// Funcion para configurar el timer
void tempo_config(void) {
    timer_init(timer_gpo, timer_ind, &timer_config);  // Inicializa el timer con la configuracion especificada
    timer_set_counter_value(timer_gpo, timer_ind, 0); // Reinicia el contador del timer a 0
    timer_set_alarm_value(timer_gpo, timer_ind, ALARM_SEG * TIMER_SCALE);  // Configura el valor de alarma
    timer_enable_intr(timer_gpo, timer_ind);  // Habilita la generacion de interrupciones
    timer_isr_callback_add(timer_gpo, timer_ind, timer_gp_isr_cb, 
    NULL, 0); // Asocia la funcion de callback a la interrupcion
}
