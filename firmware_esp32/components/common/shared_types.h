// shared_types.h (or stream_data.h)
// Define your shared queue structures here

#ifndef SHARED_TYPES_H
#define SHARED_TYPES_H

#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "hal/adc_types.h"

#include <stdint.h>

typedef struct {
    uint16_t shoulder_angle;
    uint16_t elbow_angle;
    uint16_t base_angle;
} MotorData_t;

typedef struct {
    uint8_t source_id;     // e.g., 1 for TCP, 2 for ADC
    MotorData_t payload_value; // e.g., motor angle or speed
} StreamData_t;

typedef enum {
    SOURCE_TCP = 1,
    SOURCE_ADC = 2
} DataSource_t;

typedef struct  {
    adc_channel_t channel;
    QueueHandle_t queue_handle;
} ADCTaskConfig_t;

#endif // SHARED_TYPES_H