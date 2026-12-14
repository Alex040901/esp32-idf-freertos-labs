#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

// Definición de pines GPIO para los LEDs y botones
#define LED_VERDE    GPIO_NUM_25     
#define LED_AMARILLO GPIO_NUM_26     
#define LED_ROJO     GPIO_NUM_27     
#define LED_AZUL     GPIO_NUM_14     // LED azul indica que el sistema esta pausado
#define LED_Naranja  GPIO_NUM_12     // LED naranja parpadea al iniciar cada estado

#define BTN_START    GPIO_NUM_32     
#define BTN_PAUSE    GPIO_NUM_33     

static const char *TAG = "SEMAFORO"; // Etiqueta para mensajes de consola

static TaskHandle_t semaforo_task_handle = NULL; // Handle de la tarea del semaforo

// Variables compartidas entre interrupciones y tareas
static volatile bool activar = false; // Señal para activar el semaforo
static volatile bool pausar = false;  // Señal para pausar o reanudar el semaforo

// Enum que define los estados posibles del semaforo
typedef enum {
    ESTADO_VERDE,
    ESTADO_AMARILLO,
    ESTADO_ROJO
} estado_semaforo_t;

static estado_semaforo_t estado_actual = ESTADO_VERDE; // Estado inicial del semaforo

// ISR del botan de inicio
static void IRAM_ATTR isr_start_handler(void *arg) {
    activar = true; // Activa el semaforo cuando se presiona el boton
}

// ISR del boton de pausa
static void IRAM_ATTR isr_pause_handler(void *arg) {
    pausar = !pausar; // Cambia entre pausa y reanudacion
}

// Funcion de configuracion de los pines GPIO
static void config_gpio() {
    // Configuracion para los LEDs (salidas)
    gpio_config_t io_conf_leds = {
        .pin_bit_mask = (1ULL << LED_VERDE) | (1ULL << LED_AMARILLO) | (1ULL << LED_ROJO) |
                        (1ULL << LED_AZUL) | (1ULL << LED_Naranja), // Incluye todos los LEDs
        .mode = GPIO_MODE_OUTPUT,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf_leds);

    // Configuracion para los botones, entradas con interrupción por flanco de subida
    gpio_config_t io_conf_btns = {
        .pin_bit_mask = (1ULL << BTN_START) | (1ULL << BTN_PAUSE),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_POSEDGE
    };
    gpio_config(&io_conf_btns);

    // Instalar y asociar las ISRs a los botones
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BTN_START, isr_start_handler, NULL);
    gpio_isr_handler_add(BTN_PAUSE, isr_pause_handler, NULL);
}

// Tarea principal que maneja el ciclo del semaforo
static void semaforo_task(void *arg) {
    while (1) {
        // Si se activa la pausa
        if (pausar) {
            gpio_set_level(LED_AZUL, 1); // Encender LED azul como indicador de pausa
            ESP_LOGI(TAG, "Pausa");
            vTaskDelay(pdMS_TO_TICKS(100)); // Espera mientras esta en pausa
            continue;
        } else {
            gpio_set_level(LED_AZUL, 0); // Apagar LED azul al reanudar
        }

        // Parpadeo corto del LED naranja al iniciar cada estado
        gpio_set_level(LED_Naranja, 1);
        vTaskDelay(pdMS_TO_TICKS(100));
        gpio_set_level(LED_Naranja, 0);

        // Logica de transicion entre estados del semaforo
        switch (estado_actual) {
            case ESTADO_VERDE:
                ESP_LOGI(TAG, "Luz VERDE");
                gpio_set_level(LED_VERDE, 1);     // Encender LED verde
                gpio_set_level(LED_AMARILLO, 0);
                gpio_set_level(LED_ROJO, 0);
                // Espera durante 3 segundos pero verificando si hay pausa
                for (int i = 0; i < 3000 && !pausar; i += 100) {
                    vTaskDelay(pdMS_TO_TICKS(100));
                }
                if (!pausar) {
                    estado_actual = ESTADO_AMARILLO; // Cambiar al siguiente estado
                }
                break;

            case ESTADO_AMARILLO:
                ESP_LOGI(TAG, "Luz AMARILLA");
                gpio_set_level(LED_VERDE, 0);
                gpio_set_level(LED_AMARILLO, 1);  // Encender LED amarillo
                gpio_set_level(LED_ROJO, 0);
                // Espera durante 1 segundo
                for (int i = 0; i < 1000 && !pausar; i += 100) {
                    vTaskDelay(pdMS_TO_TICKS(100));
                }
                if (!pausar) {
                    estado_actual = ESTADO_ROJO;
                }
                break;

            case ESTADO_ROJO:
                ESP_LOGI(TAG, "Luz ROJA");
                gpio_set_level(LED_VERDE, 0);
                gpio_set_level(LED_AMARILLO, 0);
                gpio_set_level(LED_ROJO, 1);     // Encender LED rojo
                // Espera durante 3 segundos
                for (int i = 0; i < 3000 && !pausar; i += 100) {
                    vTaskDelay(pdMS_TO_TICKS(100));
                }
                if (!pausar) {
                    estado_actual = ESTADO_VERDE; // Reinicia el ciclo
                }
                break;
        }

        // Pequeño delay para evitar carga innecesaria de CPU
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// Función principal del programa
void app_main(void) {
    config_gpio(); // Configura GPIOs

    // Crea la tarea del semaforo en un nucleo especifico y la suspende al inicio
    xTaskCreatePinnedToCore(semaforo_task, "semaforo_task", 2048, NULL,
     5, &semaforo_task_handle, 1);
    vTaskSuspend(semaforo_task_handle); // Se inicia en pausa

    ESP_LOGI(TAG, "GPIO33: %d", gpio_get_level(BTN_PAUSE)); // Mensaje en consola de estado del boton

    while (1) {
        if (activar) {
            activar = false; // Restablece la señal
            ESP_LOGI(TAG, "Iniciando semaforo");
            vTaskResume(semaforo_task_handle); // Reanuda la tarea del semaforo
        }
        vTaskDelay(pdMS_TO_TICKS(100)); // Espera antes de volver a checar
    }
}
