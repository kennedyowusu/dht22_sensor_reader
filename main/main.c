#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "dht22.h"
#include "led_controller.h"
#include "esp_log.h"

static const char *TAG = "MAIN";

// Queues
QueueHandle_t sensorQueue;
QueueHandle_t displayQueue;

// Data structures
typedef struct {
    float temperature;
    float humidity;
    uint32_t timestamp;
} sensor_reading_t;

typedef struct {
    float avg_temperature;
    float avg_humidity;
    uint32_t sample_count;
} processed_data_t;

// Sensor Task - Reads DHT22
void sensor_task(void *parameter) {
    dht22_data_t dht_data;
    sensor_reading_t reading;
    uint32_t success_count = 0;
    uint32_t error_count = 0;

    ESP_LOGI(TAG, "Sensor task started");

    // Wait 2 seconds for DHT22 to stabilize
    vTaskDelay(pdMS_TO_TICKS(2000));

    while(1) {
        esp_err_t ret = dht22_read(&dht_data);

        if(ret == ESP_OK && dht_data.valid) {
            reading.temperature = dht_data.temperature;
            reading.humidity = dht_data.humidity;
            reading.timestamp = xTaskGetTickCount() * portTICK_PERIOD_MS;
            success_count++;

            if(xQueueSend(sensorQueue, &reading, pdMS_TO_TICKS(100)) == pdPASS) {
                ESP_LOGI(TAG, "Sensor [%lu]: %.1f°C, %.1f%%",
                         success_count, reading.temperature, reading.humidity);
            } else {
                ESP_LOGW(TAG, "Sensor queue full!");
            }
        } else {
            error_count++;
            ESP_LOGE(TAG, "Read failed (errors: %lu)", error_count);
        }

        // DHT22 needs minimum 2 seconds between reads
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

// Processor Task - Calculates averages
void processor_task(void *parameter) {
    sensor_reading_t received;
    processed_data_t processed;

    // Circular buffers for averaging
    float temp_buffer[5] = {0};
    float humid_buffer[5] = {0};
    uint8_t buffer_index = 0;
    uint32_t sample_count = 0;

    ESP_LOGI(TAG, "Processor task started");

    while(1) {
        if(xQueueReceive(sensorQueue, &received, portMAX_DELAY) == pdPASS) {
            // Store in circular buffer
            temp_buffer[buffer_index] = received.temperature;
            humid_buffer[buffer_index] = received.humidity;
            buffer_index = (buffer_index + 1) % 5;
            sample_count++;

            // Calculate averages
            float temp_sum = 0, humid_sum = 0;
            uint8_t count = (sample_count < 5) ? sample_count : 5;

            for(int i = 0; i < count; i++) {
                temp_sum += temp_buffer[i];
                humid_sum += humid_buffer[i];
            }

            processed.avg_temperature = temp_sum / count;
            processed.avg_humidity = humid_sum / count;
            processed.sample_count = sample_count;

            ESP_LOGI(TAG, "Processor: Avg Temp=%.1f°C, Avg Humid=%.1f%% (samples: %lu)",
                     processed.avg_temperature, processed.avg_humidity,
                     processed.sample_count);

            xQueueSend(displayQueue, &processed, pdMS_TO_TICKS(100));
        }
    }
}

// Display Task - Controls LED based on temperature
void display_task(void *parameter) {
    processed_data_t data;
    led_pattern_t current_pattern = LED_PATTERN_OFF;

    ESP_LOGI(TAG, "Display task started");

    while(1) {
        if(xQueueReceive(displayQueue, &data, portMAX_DELAY) == pdPASS) {
            led_pattern_t new_pattern;

            // Temperature thresholds
            if(data.avg_temperature < 20.0) {
                new_pattern = LED_PATTERN_BLINK_SLOW;  // Cold
            } else if(data.avg_temperature < 25.0) {
                new_pattern = LED_PATTERN_ON;          // Comfortable
            } else if(data.avg_temperature < 30.0) {
                new_pattern = LED_PATTERN_BLINK_FAST;  // Warm
            } else {
                new_pattern = LED_PATTERN_SOS;         // Hot
            }

            if(new_pattern != current_pattern) {
                led_set_pattern(new_pattern);
                current_pattern = new_pattern;
                ESP_LOGI(TAG, "Display: Pattern changed (%.1f°C)", data.avg_temperature);
            }
        }
    }
}

// Stats Task
void stats_task(void *parameter) {
    ESP_LOGI(TAG, "Stats task started");

    while(1) {
        vTaskDelay(pdMS_TO_TICKS(30000));  // Every 30 seconds

        ESP_LOGI(TAG, "=== System Stats ===");
        ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());
        ESP_LOGI(TAG, "Sensor queue: %d", uxQueueMessagesWaiting(sensorQueue));
        ESP_LOGI(TAG, "Display queue: %d", uxQueueMessagesWaiting(displayQueue));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== DHT22 Sensor Reader ===");

    // Initialize LED
    led_config_t led_cfg = {
        .gpio_num = GPIO_NUM_2,
        .active_high = true
    };

    if(led_init(&led_cfg) != ESP_OK) {
        ESP_LOGE(TAG, "LED init failed");
        return;
    }

    // Initialize DHT22
    dht22_config_t dht_cfg = {
        .gpio_num = GPIO_NUM_4  // Change to your GPIO pin
    };

    if(dht22_init(&dht_cfg) != ESP_OK) {
        ESP_LOGE(TAG, "DHT22 init failed");
        return;
    }

    // Create queues
    sensorQueue = xQueueCreate(10, sizeof(sensor_reading_t));
    displayQueue = xQueueCreate(5, sizeof(processed_data_t));

    if(!sensorQueue || !displayQueue) {
        ESP_LOGE(TAG, "Queue creation failed");
        return;
    }

    // Create tasks
    xTaskCreate(sensor_task, "Sensor", 3072, NULL, 5, NULL);
    xTaskCreate(processor_task, "Processor", 3072, NULL, 4, NULL);
    xTaskCreate(display_task, "Display", 3072, NULL, 3, NULL);
    xTaskCreate(stats_task, "Stats", 2048, NULL, 1, NULL);

    ESP_LOGI(TAG, "System initialized. Waiting for DHT22 readings...");
}
