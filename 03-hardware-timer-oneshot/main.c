// Agregamos las librerias necesarias para control de GPIO, Timer y tareas de FreeRTOS
#include "driver/gpio.h"
#include "driver/timer.h"
#include "driver/timer_types_legacy.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gpio_num.h"

// Definimos los pines GPIO
#define LED GPIO_NUM_2          // LED conectado al GPIO 2
#define BTN_ON GPIO_NUM_15      // Boton ON con temporizador de 5 segundos
#define BTN_ON1 GPIO_NUM_16     // Boton ON con temporizador de 2 segundos
#define BTN_OFF GPIO_NUM_4      // Boton OFF con temporizador de 10 segundos

// Configuramos el timer
#define TIMER_DIVIDER 80                               // Divisor del reloj del timer
#define TIMER_SCALE ((80*1000*1000)/TIMER_DIVIDER)     // Escala para convertir segundos a ticks del timer

// Definimos los tiempos para la alarma del timer en segundos
#define TIMER_ON_SEG 5
#define TIMER_ON 2
#define TIMER_OFF_SEG 10

// Variables para indicar el estado deseado del LED
static bool encender = true;   // Variable para encender el LED
static bool apagar = false;    // Variable para apagar el LED

// Callback de la interrupcion del timer
// Esta funcion se ejecuta cuando se dispara la alarma del timer
static bool IRAM_ATTR timer_isr_callback(void *arg) {
    bool estado = *(bool *)arg;          // Se obtiene el valor de encender o apagar
    gpio_set_level(LED, estado);         // Se establece el nivel del pin LED
    return false;                        // No se re dispara la interrupcion o sea auto_reload es false
}

void app_main(void) {
    // Configuracion inicial del pin del LED como salida
    gpio_set_direction(LED, GPIO_MODE_OUTPUT);
    
    // Configuracion de los pines de los botones como entrada con resistencia de pull-down habilitada
    gpio_set_direction(BTN_ON, GPIO_MODE_INPUT);
    gpio_pulldown_en(BTN_ON);
    
    gpio_set_direction(BTN_ON1, GPIO_MODE_INPUT);
    gpio_pulldown_en(BTN_ON1);
    
    gpio_set_direction(BTN_OFF, GPIO_MODE_INPUT);
    gpio_pulldown_en(BTN_OFF);

    // Configuracion del timer
    timer_config_t config = {
        .divider = TIMER_DIVIDER,                // Se establece el divisor de reloj
        .counter_dir = TIMER_COUNT_UP,            // El timer cuenta hacia arriba
        .counter_en = TIMER_PAUSE,                // El timer inicia en pausa
        .alarm_en = TIMER_ALARM_EN,               // Se habilita la alarma del timer
        .auto_reload = false,                     // No se recarga automaticamente solo se ejecuta una sola vez
        //.clk_src = TIMER_SRC_CLK_APB,           
    };

    // Inicializacion del timer (grupo 0, timer 0)
    timer_init(TIMER_GROUP_0, TIMER_0, &config);

    // Bucle principal
    while (1) {
        
        // Si se presiona el boton BTN_ON (GPIO 15)
        if (gpio_get_level(BTN_ON)) {
            // Reconfiguracion del timer
            timer_init(TIMER_GROUP_0, TIMER_0, &config);
            timer_enable_intr(TIMER_GROUP_0, TIMER_0);
            timer_set_counter_value(TIMER_GROUP_0, TIMER_0, 0);    // Se reinicia el contador a 0
            
            // Se establece la alarma para TIMER_ON_SEG segundos
            timer_set_alarm_value(TIMER_GROUP_0, TIMER_0, TIMER_SCALE * TIMER_ON_SEG);
            
            // Se actualiza el callback de la interrupcion
            timer_isr_callback_remove(TIMER_GROUP_0, TIMER_0);
            timer_isr_callback_add(TIMER_GROUP_0, TIMER_0, timer_isr_callback, 
            (void *)&encender, 0);
            
            // Se inicia el timer
            timer_start(TIMER_GROUP_0, TIMER_0);
            
            // Pequeña espera para evitar rebote del boton
            vTaskDelay(pdMS_TO_TICKS(500));
        }
        
        // Si se presiona el boton BTN_ON1 (GPIO 16)
        if (gpio_get_level(BTN_ON1)) {
            // Reconfiguracion del timer
            timer_init(TIMER_GROUP_0, TIMER_0, &config);
            timer_enable_intr(TIMER_GROUP_0, TIMER_0);
            timer_set_counter_value(TIMER_GROUP_0, TIMER_0, 0);    // Se reinicia el contador a 0
            
            // Se establece la alarma para TIMER_ON segundos
            timer_set_alarm_value(TIMER_GROUP_0, TIMER_0, TIMER_SCALE * TIMER_ON);
            
            // Se actualiza el callback de la interrupcion
            timer_isr_callback_remove(TIMER_GROUP_0, TIMER_0);
            timer_isr_callback_add(TIMER_GROUP_0, TIMER_0, timer_isr_callback, 
            (void *)&encender, 0);
            
            // Se inicia el timer
            timer_start(TIMER_GROUP_0, TIMER_0);
            
            // Pequeña espera para evitar rebote del boton
            vTaskDelay(pdMS_TO_TICKS(500));
        }

        // Si se presiona el boton BTN_OFF (GPIO 4)
        if (gpio_get_level(BTN_OFF)) {
            // Reconfiguracion del timer
            timer_init(TIMER_GROUP_0, TIMER_0, &config);
            timer_enable_intr(TIMER_GROUP_0, TIMER_0);
            timer_set_counter_value(TIMER_GROUP_0, TIMER_0, 0);    // Se reinicia el contador a 0
            
            // Se establece la alarma para TIMER_OFF_SEG segundos
            timer_set_alarm_value(TIMER_GROUP_0, TIMER_0, TIMER_SCALE * TIMER_OFF_SEG);
            
            // Se actualiza el callback de la interrupcion
            timer_isr_callback_remove(TIMER_GROUP_0, TIMER_0);
            timer_isr_callback_add(TIMER_GROUP_0, TIMER_0, timer_isr_callback, 
            (void *)&apagar, 0);
            
            // Se inicia el timer
            timer_start(TIMER_GROUP_0, TIMER_0);
            
            // Pequeña espera para evitar rebote del boton
            vTaskDelay(pdMS_TO_TICKS(500));
        }

        // Espera corta entre iteraciones para reducir consumo de CPU
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
