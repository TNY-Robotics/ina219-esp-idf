/*
 * INA219 ESP-IDF Driver by TNY Robotics
 *
 * SPDX-FileCopyrightText: 2025 TNY Robotics
 * SPDX-License-Identifier: MIT
 * 
 * 
 * Copyright (C) 2025 TNY Robotics
 * 
 * This file is part of the INA219 ESP-IDF Driver.
 * 
 * License: MIT
 * Repository: https://github.com/tny-robotics/ina219-esp-idf
 * 
 * Author: TNY Robotics
 * Date: 11/05/2026
 * Version: 1.0
 */

#pragma once
#include <esp_err.h>
#include <driver/i2c_master.h>

#ifdef __cplusplus
extern "C" {
#endif

#define INA219_DEFAULT_ADDR 0x40 // A0 and A1 to GND
#define INA219_DEFAULT_CLOCK 100000 // can be way higher if needed, INA219 supports fast mode and even high speed 2.56 Mhz

/** @brief Bus voltage range options */
typedef enum {
    INA219_BUS_VOLTAGE_RANGE_16V = 0x00, /**< 0-16V Range */
    INA219_BUS_VOLTAGE_RANGE_32V = 0x01  /**< 0-32V Range */
} ina219_bus_voltage_range_t;

/** @brief PGA Gain and Shunt Voltage Range */
typedef enum {
    INA219_GAIN_1_40MV  = 0x00, /**< Gain 1, +/- 40mV Range */
    INA219_GAIN_2_80MV  = 0x01, /**< Gain 2, +/- 80mV Range */
    INA219_GAIN_4_160MV = 0x02, /**< Gain 4, +/- 160mV Range */
    INA219_GAIN_8_320MV = 0x03  /**< Gain 8, +/- 320mV Range */
} ina219_gain_t;

/** @brief ADC Resolution and Hardware Averaging settings */
typedef enum {
    INA219_ADC_9BIT_1SAMP   = 0x00, /**< 9-bit, 1 sample (84us) */
    INA219_ADC_10BIT_1SAMP  = 0x01, /**< 10-bit, 1 sample (148us) */
    INA219_ADC_11BIT_1SAMP  = 0x02, /**< 11-bit, 1 sample (276us) */
    INA219_ADC_12BIT_1SAMP  = 0x03, /**< 12-bit, 1 sample (532us) */
    INA219_ADC_12BIT_2SAMP  = 0x09, /**< 12-bit, 2 samples averaged (1.06ms) */
    INA219_ADC_12BIT_4SAMP  = 0x0A, /**< 12-bit, 4 samples averaged (2.13ms) */
    INA219_ADC_12BIT_8SAMP  = 0x0B, /**< 12-bit, 8 samples averaged (4.26ms) */
    INA219_ADC_12BIT_16SAMP = 0x0C, /**< 12-bit, 16 samples averaged (8.51ms) */
    INA219_ADC_12BIT_32SAMP = 0x0D, /**< 12-bit, 32 samples averaged (17.02ms) */
    INA219_ADC_12BIT_64SAMP = 0x0E, /**< 12-bit, 64 samples averaged (34.05ms) */
    INA219_ADC_12BIT_128SAMP= 0x0F  /**< 12-bit, 128 samples averaged (68.10ms) */
} ina219_adc_res_avg_t;

/** @brief Operating Modes */
typedef enum {
    INA219_MODE_POWER_DOWN = 0x00,
    INA219_MODE_SHUNT_TRIG = 0x01,
    INA219_MODE_BUS_TRIG   = 0x02,
    INA219_MODE_SHUNT_BUS_TRIG = 0x03,
    INA219_MODE_ADC_DISABLE = 0x04,
    INA219_MODE_SHUNT_CONT = 0x05,
    INA219_MODE_BUS_CONT   = 0x06,
    INA219_MODE_SHUNT_BUS_CONT = 0x07 /**< Default continuous mode */
} ina219_mode_t;

/**
 * @brief Structure containing basic information about the INA219 device.
 * This structure holds the I2C address and clock speed required to communicate
 * with the INA219 sensor.
 */
typedef struct {
    uint16_t address;      /**< I2C address of the INA219 device */
    uint32_t clock_speed;  /**< I2C clock speed in Hz */
} ina219_info_t;

/**
 * @brief Structure for configuring the INA219 device.
 */
typedef struct {
    ina219_bus_voltage_range_t bus_voltage_range;
    ina219_gain_t gain;
    ina219_adc_res_avg_t badc_res; /**< Bus ADC resolution/averaging */
    ina219_adc_res_avg_t sadc_res; /**< Shunt ADC resolution/averaging */
    ina219_mode_t mode;
    
    // Variables pour la calibration interne (Pour que l'INA219 calcule lui-même le courant)
    float shunt_resistor_ohms; /**< Value of the shunt resistor (e.g., 0.1) */
    float max_expected_current_A; /**< Maximum expected current in Amps (e.g., 3.2) */
} ina219_config_t;

#ifdef __cplusplus
#define INA219_DEFAULT_INFO() ina219_info_t{INA219_DEFAULT_ADDR, INA219_DEFAULT_CLOCK}
#define INA219_DEFAULT_CONFIG() ina219_config_t{ \
    INA219_BUS_VOLTAGE_RANGE_32V, \
    INA219_GAIN_8_320MV, \
    INA219_ADC_12BIT_128SAMP, \
    INA219_ADC_12BIT_128SAMP, \
    INA219_MODE_SHUNT_BUS_CONT, \
    0.1f, \
    3.2f \
}
#else
#define INA219_DEFAULT_INFO() ((ina219_info_t){\
    .address = INA219_DEFAULT_ADDR,\
    .clock_speed = INA219_DEFAULT_CLOCK\
})
#define INA219_DEFAULT_CONFIG() ((ina219_config_t){\
    .bus_voltage_range = INA219_BUS_VOLTAGE_RANGE_32V,\
    .gain = INA219_GAIN_8_320MV,\
    .badc_res = INA219_ADC_12BIT_128SAMP,\
    .sadc_res = INA219_ADC_12BIT_128SAMP,\
    .mode = INA219_MODE_SHUNT_BUS_CONT,\
    .shunt_resistor_ohms = 0.1f,\
    .max_expected_current_A = 3.2f\
})
#endif

/**
 * @brief Handle structure for the INA219 device.
 * This structure contains the I2C master device handle used for communication
 * with the INA219 controller.
 */
typedef struct {
    i2c_master_dev_handle_t dev_handle; /**< I2C master device handle */
    float current_lsb; 
    float power_lsb;
} ina219_handle_t;

/**
 * @brief Create and initialize a INA219 device handle.
 *
 * @param i2c_bus_handle Handle to the I2C master bus.
 * @param info Configuration information for the INA219 device.
 * @param out_handle Pointer to store the created INA219 handle.
 * @return
 *      - ESP_OK: Success
 *      - ESP_ERR_INVALID_ARG: Invalid arguments
 *      - ESP_FAIL: Initialization failed
 */
esp_err_t ina219_create(i2c_master_bus_handle_t i2c_bus_handle, ina219_info_t info, ina219_handle_t* out_handle);

/**
 * @brief Configure the INA219 device with the specified settings.
 *
 * @param handle Handle pointer to the INA219 device.
 * @param config Configuration parameters for the INA219.
 * @note Passing handle as a pointer because ina219_config() will set `current_lsb` and `power_lsb` values in it
 * @return
 *      - ESP_OK: Success
 *      - ESP_ERR_INVALID_ARG: Invalid arguments
 *      - ESP_FAIL: Configuration failed
 */
esp_err_t ina219_config(ina219_handle_t* handle, ina219_config_t config);

/**
 * @brief Reset the INA219 device to its default state.
 *
 * @param handle Handle to the INA219 device.
 * @return
 *      - ESP_OK: Success
 *      - ESP_FAIL: Reset failed
 */
esp_err_t ina219_reset(ina219_handle_t handle);

/**
 * @brief Put the INA219 device into sleep mode to save power.
 *
 * @param handle Handle to the INA219 device.
 * @return
 *      - ESP_OK: Success
 *      - ESP_FAIL: Sleep mode failed
 */
esp_err_t ina219_sleep(ina219_handle_t handle);

/**
 * @brief Wake up the INA219 device from sleep mode.
 *
 * @param handle Handle to the INA219 device.
 * @param mode Optional parameter to specify the mode to set upon wake-up (default is SHUNT_BUS_CONT).
 * @return
 *      - ESP_OK: Success
 *      - ESP_FAIL: Wake-up failed
 */
#ifdef __cplusplus
esp_err_t ina219_wake_up(ina219_handle_t handle, ina219_mode_t mode = INA219_MODE_SHUNT_BUS_CONT);
#else
esp_err_t ina219_wake_up(ina219_handle_t handle, ina219_mode_t mode);
#endif

/**
 * @brief Get the bus voltage in volts.
 *
 * @param handle Handle to the INA219 device.
 * @param voltage_v Pointer to store the retrieved bus voltage in volts.
 * @return
 *      - ESP_OK: Success
 *      - ESP_ERR_INVALID_ARG: Invalid arguments
 *      - ESP_FAIL: Failed to read bus voltage
 */
esp_err_t ina219_get_bus_voltage_V(ina219_handle_t handle, float* voltage_v);

/**
 * @brief Get the shunt voltage in millivolts.
 *
 * @param handle Handle to the INA219 device.
 * @param voltage_mv Pointer to store the retrieved shunt voltage in millivolts.
 * @return
 *      - ESP_OK: Success
 *      - ESP_ERR_INVALID_ARG: Invalid arguments
 *      - ESP_FAIL: Failed to read shunt voltage
 */
esp_err_t ina219_get_shunt_voltage_mV(ina219_handle_t handle, float* voltage_mv);

/**
 * @brief Get the current in milliamperes.
 *
 * @param handle Handle to the INA219 device.
 * @param current_ma Pointer to store the retrieved current in milliamperes.
 * @return
 *      - ESP_OK: Success
 *      - ESP_ERR_INVALID_ARG: Invalid arguments
 *      - ESP_FAIL: Failed to read current
 */
esp_err_t ina219_get_current_mA(ina219_handle_t handle, float* current_ma);

/**
 * @brief Get the power in milliwatts.
 *
 * @param handle Handle to the INA219 device.
 * @param power_mw Pointer to store the retrieved power in milliwatts.
 * @return
 *      - ESP_OK: Success
 *      - ESP_ERR_INVALID_ARG: Invalid arguments
 *      - ESP_FAIL: Failed to read power
 */
esp_err_t ina219_get_power_mW(ina219_handle_t handle, float* power_mw);

/**
 * @brief Delete and release resources associated with the INA219 device handle.
 *
 * @param handle Handle to the INA219 device.
 * @return
 *      - ESP_OK: Success
 *      - ESP_FAIL: Deletion failed
 */
esp_err_t ina219_delete(ina219_handle_t handle);

#ifdef __cplusplus
}
#endif