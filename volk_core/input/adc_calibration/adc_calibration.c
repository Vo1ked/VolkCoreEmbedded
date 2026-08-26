#include <stdio.h>
#include "volk_core/input/adc_calibration.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"

const adc_calibration_method_t callibration_methods = {
    adc_calibration_start,
    adc_calibration_stop,
    adc_calibration_get_last_result
};

static const char *const LOG_TAG = "ldr_sma";

esp_err_t adc_calibration_init(adc_calibration_t* calibration,const adc_calibration_config_t* config){
	esp_err_t result;
	calibration->configuration = *config;
	adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = config->calibration_configuration.unit_id,
    };
    result = adc_oneshot_new_unit(&unit_config, &calibration->adc_handle);
    if (result != ESP_OK) 
    	return result;
    
    adc_oneshot_chan_cfg_t adc_channel_configuration = {
        .bitwidth = calibration->configuration.calibration_configuration.bitwidth,
        .atten = calibration->configuration.calibration_configuration.atten,
    };
    calibration->adc_channel_configuration = adc_channel_configuration;
    result = adc_oneshot_config_channel(
		calibration->adc_handle, 
		calibration->configuration.calibration_configuration.chan, 
		&calibration->adc_channel_configuration);
		
	if (result != ESP_OK) 
    	return result;
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    result = adc_cali_create_scheme_curve_fitting(
		 &calibration->configuration.calibration_configuration,
     &calibration->calibration_handle);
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
    return false;
#endif
    return result;
};
