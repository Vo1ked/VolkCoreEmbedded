#include "volk_core/input/potentiometer.h"

#include <stddef.h>

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"

#define TABLE_HEADER_INTERVAL 15U

static const char *LOG_TAG = "potentiometer";

static adc_oneshot_unit_handle_t adc_handle = NULL;
static adc_cali_handle_t calibration_handle = NULL;
static potentiometer_configuration_t potentiometer_configuration;
static uint32_t maximum_raw_value = 0;
static uint32_t measurement_count = 0;
static bool is_initialized = false;
static bool is_calibration_available = false;
static bool are_logs_enabled = false;

static void print_table_header(void)
{
    ESP_LOGI(LOG_TAG, "%-6s %-14s %-12s %-10s", "raw", "calculated(mV)", "cali(mV)", "error(%%)");
    ESP_LOGI(LOG_TAG, "------------------------------------------------");
}

static void log_measurement(const potentiometer_data_t *potentiometer_data)
{
    if (!are_logs_enabled) {
        return;
    }

    if (measurement_count % TABLE_HEADER_INTERVAL == 0) {
        print_table_header();
    }

    float error_percent = 0.0f;

    if (potentiometer_data->calibrated_voltage_mv > 0) {
        float voltage_difference = (float)(potentiometer_data->calculated_voltage_mv - potentiometer_data->calibrated_voltage_mv);

        if (voltage_difference < 0.0f) {
            voltage_difference = -voltage_difference;
        }

        error_percent = voltage_difference / (float)potentiometer_data->calibrated_voltage_mv * 100.0f;
    }

    ESP_LOGI(LOG_TAG, "%-6d %-14d %-12d %-10.2f", potentiometer_data->raw_value, potentiometer_data->calculated_voltage_mv, potentiometer_data->calibrated_voltage_mv, error_percent);
}

esp_err_t potentiometer_init(const potentiometer_configuration_t *configuration, bool logs_enabled)
{
    if (configuration == NULL || configuration->reference_voltage_mv == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    if (is_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (configuration->bitwidth < ADC_BITWIDTH_9 || configuration->bitwidth > ADC_BITWIDTH_13) {
        return ESP_ERR_INVALID_ARG;
    }

    adc_oneshot_unit_init_cfg_t unit_configuration = {
        .unit_id = configuration->adc_unit,
        .ulp_mode = ADC_ULP_MODE_DISABLE
    };

    esp_err_t error = adc_oneshot_new_unit(&unit_configuration, &adc_handle);

    if (error != ESP_OK) {
        return error;
    }

    adc_oneshot_chan_cfg_t channel_configuration = {
        .atten = configuration->attenuation,
        .bitwidth = configuration->bitwidth
    };

    error = adc_oneshot_config_channel(adc_handle, configuration->adc_channel, &channel_configuration);

    if (error != ESP_OK) {
        adc_oneshot_del_unit(adc_handle);
        adc_handle = NULL;
        return error;
    }

    adc_cali_curve_fitting_config_t calibration_configuration = {
        .unit_id = configuration->adc_unit,
        .chan = configuration->adc_channel,
        .atten = configuration->attenuation,
        .bitwidth = configuration->bitwidth
    };

    error = adc_cali_create_scheme_curve_fitting(&calibration_configuration, &calibration_handle);
    is_calibration_available = error == ESP_OK;

    if (error != ESP_OK && error != ESP_ERR_NOT_SUPPORTED) {
        adc_oneshot_del_unit(adc_handle);
        adc_handle = NULL;
        return error;
    }

    potentiometer_configuration = *configuration;
    maximum_raw_value = (1U << (uint32_t)configuration->bitwidth) - 1U;
    are_logs_enabled = logs_enabled;
    is_initialized = true;

    if (are_logs_enabled && !is_calibration_available) {
        ESP_LOGW(LOG_TAG, "ADC calibration is unavailable, calculated voltage will be used");
    }

    return ESP_OK;
}

esp_err_t potentiometer_read(potentiometer_data_t *potentiometer_data)
{
    if (!is_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (potentiometer_data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t error = adc_oneshot_read(adc_handle, potentiometer_configuration.adc_channel, &potentiometer_data->raw_value);

    if (error != ESP_OK) {
        return error;
    }

    potentiometer_data->calculated_voltage_mv = (int)((uint32_t)potentiometer_data->raw_value * potentiometer_configuration.reference_voltage_mv / maximum_raw_value);
    potentiometer_data->calibrated_voltage_mv = potentiometer_data->calculated_voltage_mv;
    potentiometer_data->normalized_value = (float)potentiometer_data->raw_value / (float)maximum_raw_value;

    if (is_calibration_available) {
        error = adc_cali_raw_to_voltage(calibration_handle, potentiometer_data->raw_value, &potentiometer_data->calibrated_voltage_mv);

        if (error != ESP_OK) {
            return error;
        }
    }

    log_measurement(potentiometer_data);
    measurement_count++;

    return ESP_OK;
}
