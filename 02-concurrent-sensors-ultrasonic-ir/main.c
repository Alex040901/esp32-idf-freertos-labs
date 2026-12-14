#include <stdio.h>
#include "driver/gpio.h"
#include "driver/adc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

#define TRIG_PIN 22
#define ECHO_PIN 23
#define IR_DIGITAL_PIN 19   // D0 del sensor IR
#define IR_ANALOG_PIN ADC1_CHANNEL_6  // A0 del sensor IR, GPIO34

// Tarea para medir distancia ultrasónica
void ultrasonic_task(void *pvParameter)
{
    gpio_config_t io_conf;

    // Configurar TRIG como salida
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << TRIG_PIN);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    gpio_config(&io_conf);

    // Configurar ECHO como entrada
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << ECHO_PIN);
    gpio_config(&io_conf);

    while (1) {
        // Enviar pulso de 10 us
        gpio_set_level(TRIG_PIN, 1);
        esp_rom_delay_us(10);
        gpio_set_level(TRIG_PIN, 0);

        // Esperar a que ECHO se ponga en HIGH
        while (gpio_get_level(ECHO_PIN) == 0);
        int64_t start_time = esp_timer_get_time();

        // Esperar a que ECHO se ponga en LOW
        while (gpio_get_level(ECHO_PIN) == 1);
        int64_t end_time = esp_timer_get_time();

        // Calcular distancia en cm
        float distance = ((end_time - start_time) / 2.0) / 29.1;
        printf("Distancia ultrasónica: %.2f cm\n", distance);

        vTaskDelay(pdMS_TO_TICKS(1000)); // medir cada 1 segundo
    }
}

// Tarea para leer sensor IR
void ir_task(void *pvParameter)
{
    // Configuración digital    
    gpio_set_direction(IR_DIGITAL_PIN, GPIO_MODE_INPUT);

    // Configuración analógica
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(IR_ANALOG_PIN, ADC_ATTEN_DB_11);

    while (1) {
        // Lectura digital
        int line_detected = gpio_get_level(IR_DIGITAL_PIN);

        // Lectura analógica
        int analog_val = adc1_get_raw(IR_ANALOG_PIN);

        printf("Sensor IR - Digital: %d, Analogico: %d\n", line_detected, analog_val);

        vTaskDelay(pdMS_TO_TICKS(200)); // leer cada 200ms
    }
}

void app_main(void)
{
    // Crear tareas independientes
    xTaskCreate(ultrasonic_task, "ultrasonic_task", 4096, NULL, 5, NULL);
    xTaskCreate(ir_task, "ir_task", 4096, NULL, 5, NULL);
}
