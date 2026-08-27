#include <stdio.h>
#include <string.h>
#include "volk_core/input/adc_calibration.h"
#include "esp_err.h"
#include "esp_log.h"
#include "volk_core/timing/async_delay.h"

const adc_calibration_method_t callibration_methods = {
    adc_calibration_start,
    adc_calibration_stop,
    adc_calibration_get_last_result
};

static const char *const LOG_TAG = "ldr_sma";

void on_read_data(void* context)
{
    adc_calibration_t* calibration = (adc_calibration_t*)context;

    if (calibration == NULL || !calibration->is_running)
    {
        return;
    }

    adc_oneshot_read(calibration->configuration.adc_handle, calibration->configuration.calibration_configuration.chan, &calibration->last_result.raw_value);
    ESP_ERROR_CHECK(adc_cali_raw_to_voltage(calibration->configuration.calibration_handle, calibration->last_result.raw_value, &calibration->last_result.voltage_millivolts));
    calibration->on_update.arg = (void*)&calibration->last_result;
    calibration->on_update.callback(calibration->on_update.context,calibration->on_update.arg);
}

esp_err_t adc_calibration_init(adc_calibration_t* calibration,const adc_calibration_config_t* config){
	esp_err_t result;
	calibration->configuration = *config;

    adc_oneshot_chan_cfg_t adc_channel_configuration = {
        .bitwidth = calibration->configuration.calibration_configuration.bitwidth,
        .atten = calibration->configuration.calibration_configuration.atten,
    };
    calibration->adc_channel_configuration = adc_channel_configuration;
    result = adc_oneshot_config_channel(
		calibration->configuration.adc_handle, 
		calibration->configuration.calibration_configuration.chan, 
		&calibration->adc_channel_configuration);
		
	if (result != ESP_OK) 
    	return result;
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    result = adc_cali_create_scheme_curve_fitting(
		 &calibration->configuration.calibration_configuration,
     &calibration->configuration.calibration_handle);
    if (result == ESP_OK) {
        ESP_LOGI(LOG_TAG, "ADC calibration scheme: curve fitting");
    }
    else{
		ESP_LOGW(LOG_TAG, "ADC calibration is unavailable: %s", esp_err_to_name(result));
	}
#elif ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED	
	adc_cali_line_fitting_config_t calibration_configuration = {
        .unit_id = calibration->configuration.calibration_configuration.unit_id,
        .atten = calibration->configuration.calibration_configuration.atten,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .default_vref = 0
    };
    
    result = adc_cali_create_scheme_line_fitting(&calibration_configuration, &calibration->calibration_handle);

    if (result == ESP_OK) {
        ESP_LOGI(LOG_TAG, "ADC calibration scheme: line fitting");
    }
	else {
    	ESP_LOGW(LOG_TAG, "ADC calibration is unavailable: %s", esp_err_to_name(result));
	}
#else
    ESP_LOGW(LOG_TAG, "ADC calibration is not supported on this chip");
    return ESP_ERR_NOT_FOUND;
#endif
    return result;
};
esp_err_t adc_calibration_start(adc_calibration_t* calibration,arg_subscription_t on_update){
	esp_err_t result = ESP_ERR_INVALID_STATE;
	if (on_update.callback == NULL || calibration == NULL) {
		
			result = ESP_ERR_INVALID_ARG;
			return result;
	}
	if (calibration->is_running == true) {
		ESP_LOGI(LOG_TAG, "ADC calibration already running stop another before!");
		result = ESP_ERR_NOT_FINISHED;
		return result;
	}
	calibration->is_running = true;
	calibration->on_update = on_update;
	if (calibration->delay_subscription_id > 0) {
		async_delay_unsubscribe(calibration->configuration.async_delay,calibration->delay_subscription_id );
	}
	const subscription_t subscription = { calibration, on_read_data };
	calibration->delay_subscription_id = async_delay_every(calibration->configuration.async_delay, 
		calibration->configuration.read_delay_milliseconds,
		 subscription, "Calibration read");
	result = ESP_OK;
	
	return result;
};

esp_err_t adc_calibration_stop(adc_calibration_t* calibration){
	esp_err_t result = ESP_ERR_INVALID_STATE;
	async_delay_unsubscribe(calibration->configuration.async_delay,calibration->delay_subscription_id );
	calibration->delay_subscription_id = 0;	
	calibration->is_running = false;
		
	result = ESP_OK;
	return result;
	
};

esp_err_t adc_calibration_get_last_result(adc_calibration_t* calibration, adc_calibration_data_t* result){
	esp_err_t error_check = ESP_ERR_INVALID_STATE;
	
	result->raw_value = calibration->last_result.raw_value;
	result->voltage_millivolts = calibration->last_result.voltage_millivolts;
	
	error_check = ESP_OK;
	return error_check;
};
