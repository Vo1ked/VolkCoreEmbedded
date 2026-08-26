#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include <esp_adc/adc_oneshot.h>
#include <esp_err.h>
#include "volk_core/subscriptions/subscriptions.h"
#include "volk_core/timing/async_delay.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct adc_calibration_t adc_calibration_t;

typedef struct adc_calibration_config_t
{
	async_delay_t* async_delay;
	uint64_t read_delay_milliseconds;
	adc_cali_curve_fitting_config_t calibration_configuration;
}adc_calibration_config_t;

typedef struct adc_calibration_data_t
{
	int raw_value;
	int voltage_millivolts;
}adc_calibration_data_t;



typedef struct adc_calibration_method_t{
	esp_err_t (*start)(adc_calibration_t* calibration,arg_subscription_callback_t on_update);
	esp_err_t (*stop)(adc_calibration_t* calibration);
	esp_err_t (*get_last_result)(adc_calibration_t* calibration, adc_calibration_data_t* result);
}adc_calibration_method_t;

struct adc_calibration_t
{
    const adc_calibration_method_t* methods;
    adc_calibration_config_t configuration;
    bool initialized;
    bool is_running;
   	subscription_id_t delay_subscription_id;
   	arg_subscription_callback_t on_update;
   	adc_calibration_data_t last_result;
   	adc_oneshot_unit_handle_t adc_handle;
   	adc_cali_handle_t calibration_handle;
   	adc_oneshot_chan_cfg_t adc_channel_configuration;
};

esp_err_t adc_calibration_init(adc_calibration_t* calibration,const adc_calibration_config_t* config);
esp_err_t adc_calibration_start(adc_calibration_t* calibration,arg_subscription_callback_t on_update);
esp_err_t adc_calibration_stop(adc_calibration_t* calibration);
esp_err_t adc_calibration_get_last_result(adc_calibration_t* calibration, adc_calibration_data_t* result);
#ifdef __cplusplus
}
#endif