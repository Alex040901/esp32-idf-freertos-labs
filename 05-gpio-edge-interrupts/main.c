#include "driver/gpio.h"           // Libreria que controla los pines GPIO del ESP32
#include "freertos/FreeRTOS.h"     // Libreria que es el núcleo del sistema operativo en tiempo real
#include "freertos/task.h"         // Funciones relacionadas con tareas como vTaskDelay
#include <stdio.h>                 // Libreria estándar para imprimir mensajes con printf

// Definición de pines
#define BUTTON_POS GPIO_NUM_15     // Boton de transicion positivo conectado al pin GPIO 15
#define BUTTON_NEG GPIO_NUM_23     // Boton de transicion negativo conectado al pin GPIO 23
#define LED GPIO_NUM_2             // LED conectado al pin GPIO 2

// Variable global que puede cambiar en cualquier momento y guarda el estado actual del LED
volatile bool led_state = false;

// Banderas para indicar que se presiono un botón y se agrega volatile porque puede cambiar su estado
volatile bool button_pos_pressed = false;
volatile bool button_neg_pressed = false;

// Manejador de interrupcion para el boton de la transicion positiva cuando se presiona el boton en GPIO 15
static void IRAM_ATTR gpio_isr_handler_pos(void* arg) {
    led_state = !led_state;                   // Cambia el estado del LED
    gpio_set_level(LED, led_state);           // Actualiza el pin del LED con el nuevo estado
    button_pos_pressed = true;                // Marca que se presiono el botón positivo
}

// Manejador de interrupcion para el boton de la transicion negativa cuando se presiona el boton en GPIO 23
static void IRAM_ATTR gpio_isr_handler_neg(void* arg) {
    led_state = !led_state;                   // Cambia el estado del LED
    gpio_set_level(LED, led_state);           // Actualiza el pin del LED con el nuevo estado
    button_neg_pressed = true;                // Marca que se presiono el boton negativo
}


void app_main(void) {

    // Configuramos el pin del LED como salida
    gpio_set_direction(LED, GPIO_MODE_OUTPUT);

    // Estructura para configurar el boton de la transicion positiva GPIO 15
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_POSEDGE;        // Interrupcion en la transicion positiva
    io_conf.mode = GPIO_MODE_INPUT;               // El pin lo hacemos entrada
    io_conf.pin_bit_mask = (1ULL << BUTTON_POS);  // Aplicamos la configuración al pin 15
    io_conf.pull_down_en = GPIO_PULLDOWN_ENABLE;  // Activamos resistencia de pull-down interna
    gpio_config(&io_conf);                        // Aplicamos configuracion

    // El botón negativo GPIO 23 se configura de forma individual:
    gpio_set_direction(BUTTON_NEG, GPIO_MODE_INPUT);      // El pin lo hacemos de entrada
    gpio_pullup_en(BUTTON_NEG);                           // Activamos resistencia de pull-up interna
    gpio_set_intr_type(BUTTON_NEG, GPIO_INTR_NEGEDGE);    // Interrupcion en transicion negativa

    // Instalamos el servicio de interrupciones
    gpio_install_isr_service(0);

    // Registramos los manejadores de interrupciones para ambos botones
    gpio_isr_handler_add(BUTTON_POS, gpio_isr_handler_pos, NULL);  // Boton positivo
    gpio_isr_handler_add(BUTTON_NEG, gpio_isr_handler_neg, NULL);  // Boton negativo

    // Bucle infinito que mantiene la aplicacion ejecutandose continuamente
    while (1) {
        // Verifica si se presiono el boton positivo
        if (button_pos_pressed) {
            button_pos_pressed = false;  // Reinicia la bandera
            printf("Boton de transicion negativa presionado.\n");

        }

        // Verifica si se presiono el boton negativo
        if (button_neg_pressed) {
            button_neg_pressed = false;  // Reinicia la bandera
            printf("Boton de transicion positiva presionado.\n");
        }

        vTaskDelay(pdMS_TO_TICKS(100));  // Verifica cada 100 milisegundos
    }
}
