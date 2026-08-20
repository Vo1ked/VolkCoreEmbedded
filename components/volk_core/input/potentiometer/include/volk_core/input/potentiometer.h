#include <stdbool.h>
#include <stdint.h>

#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"

typedef struct {
    adc_unit_t adc_unit;
    adc_channel_t adc_channel;
    adc_atten_t attenuation;
    adc_bitwidth_t bitwidth;
    uint32_t reference_voltage_mv;
} potentiometer_configuration_t;

typedef struct {
    int raw_value;
    int calculated_voltage_mv;
    int calibrated_voltage_mv;
    float normalized_value;
} potentiometer_data_t;

esp_err_t potentiometer_init(const potentiometer_configuration_t *configuration, bool logs_enabled);
esp_err_t potentiometer_read(potentiometer_data_t *potentiometer_data);

