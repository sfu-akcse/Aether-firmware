#include "esp_log.h"
#include "tcp_receiver.h"
#include "wifi_sta.h"
#include "freertos/semphr.h"
#include "shared_types.h"
#include "potentiometer.h"

void arm_controller_task(void *arg);

extern "C" void app_main(void)
{    
    QueueHandle_t arm_data_queue = xQueueCreate(20, sizeof(StreamData_t));
    if (arm_data_queue == NULL) {
        ESP_LOGE("MAIN", "Failed to create queue!");
        return;
    }

    static ADCTaskConfig_t adc_config = {
        .channel = ADC_CHANNEL_6,
        .queue_handle = arm_data_queue,
    };

    initialize_adc_hardware();
    configure_potentiometer(adc_config.channel);

    ESP_LOGI("wifi", "Starting Aether Wi-Fi station");
    const esp_err_t result = wifi_sta_start();
    if (result != ESP_OK) {
        ESP_LOGE("wifi", "Wi-Fi startup failed: %s", esp_err_to_name(result));
        return;
    }


    xTaskCreatePinnedToCore(arm_controller_task, "arm_ctrl", 2048, (void *)arm_data_queue, 5, NULL, 1);

    ESP_LOGI("wifi", "Wi-Fi is ready for network services");
    const esp_err_t receiver_result = tcp_receiver_start(arm_data_queue);
    if (receiver_result != ESP_OK) {
        ESP_LOGE("wifi", "TCP receiver startup failed: %s", esp_err_to_name(receiver_result));
    }

    xTaskCreatePinnedToCore(get_pot_value_task, "potentiometer_task", 2048, &adc_config, 4, NULL, 1);
}


void arm_controller_task(void *arg) {
    QueueHandle_t data_queue = (QueueHandle_t)arg;
    StreamData_t received_data;

    while (1) {
        // Wait indefinitely for data to arrive in the queue
        if (xQueueReceive(data_queue, &received_data, portMAX_DELAY) == pdTRUE) {
            
            if (received_data.source_id == SOURCE_TCP) {
                ESP_LOGI("ARM_CTRL", "Received network command: [x: %d, y: %d, z: %d]",
                    received_data.payload_value.x,
                    received_data.payload_value.y,
                    received_data.payload_value.z
                );
                // Trigger motor movement based on TCP payload
            } 
            else if (received_data.source_id == SOURCE_ADC) {
                ESP_LOGI("ARM_CTRL", "Received manual pot value: %d", received_data.payload_value.y);
                // Trigger motor movement based on potentiometer
            }
        }
    }
}
