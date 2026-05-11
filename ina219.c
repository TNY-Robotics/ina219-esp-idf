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

#include "ina219.h"
#include <stdint.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <driver/i2c_master.h>
#include <esp_log.h>
#include <esp_check.h>
#include <math.h>

/* INA219 register */
#define INA219_REG_CONFIG       0x00
#define INA219_REG_SHUNT_VOLT   0x01
#define INA219_REG_BUS_VOLT     0x02
#define INA219_REG_POWER        0x03
#define INA219_REG_CURRENT      0x04
#define INA219_REG_CALIBRATION  0x05

/* INA219 constants */
#define INA219_BUS_VOLT_LSB     0.004f // 4mV per bit
#define INA219_SHUNT_VOLT_LSB   0.01f  // 10uV per bit (so 0.01 mV)

static esp_err_t ina219_write_reg(ina219_handle_t handle, uint8_t reg_addr, uint16_t val)
{
    // L'INA219 uses MSB first 
    uint8_t buf[3];
    buf[0] = reg_addr;
    buf[1] = (val >> 8) & 0xFF; // MSB
    buf[2] = val & 0xFF;        // LSB
    
    return i2c_master_transmit(handle.dev_handle, buf, 3, pdMS_TO_TICKS(100)); 
}

static esp_err_t ina219_read_reg(ina219_handle_t handle, uint8_t reg_addr, uint16_t *val)
{
    uint8_t buf[2];
    esp_err_t err = i2c_master_transmit_receive(handle.dev_handle, &reg_addr, 1, buf, 2, pdMS_TO_TICKS(100));
    if (err == ESP_OK) {
        // Back to ESP32's endianness
        *val = (buf[0] << 8) | buf[1];
    }
    return err;
}

esp_err_t ina219_create(i2c_master_bus_handle_t i2c_bus_handle, ina219_info_t info, ina219_handle_t* out_handle)
{
    if (out_handle == NULL)
        return ESP_ERR_NO_MEM;

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = info.address,
        .scl_speed_hz = info.clock_speed,
    };

    return i2c_master_bus_add_device(i2c_bus_handle, &dev_cfg, &out_handle->dev_handle);
}

esp_err_t ina219_config(ina219_handle_t* handle, ina219_config_t config)
{
    if (handle == NULL) return ESP_ERR_INVALID_ARG;

    // Calculate calibration value (see datasheet for details)
    // Current_LSB = MaxExpected_I / 32768
    float current_lsb = config.max_expected_current_A / 32768.0f;
    
    // Cal = trunc(0.04096 / (Current_LSB * R_shunt))
    uint16_t cal_val = (uint16_t)truncf(0.04096f / (current_lsb * config.shunt_resistor_ohms));

    // Save in handle for reading functions
    handle->current_lsb = current_lsb;
    handle->power_lsb = current_lsb * 20.0f; // Power LSB is always 20x the Current LSB on the INA219

    // Send to Calibration register
    esp_err_t err = ina219_write_reg(*handle, INA219_REG_CALIBRATION, cal_val);
    if (err != ESP_OK) return err;

    // Build configuration register value
    uint16_t cfg_val = 0;
    cfg_val |= (config.bus_voltage_range << 13);
    cfg_val |= (config.gain << 11);
    cfg_val |= (config.badc_res << 7);
    cfg_val |= (config.sadc_res << 3);
    cfg_val |= config.mode;

    // Send to Configuration register
    return ina219_write_reg(*handle, INA219_REG_CONFIG, cfg_val);
}

esp_err_t ina219_reset(ina219_handle_t handle)
{
    // Bit 15 of CONFIG register triggers a reset when set to 1.
    return ina219_write_reg(handle, INA219_REG_CONFIG, 0x8000);
}

esp_err_t ina219_sleep(ina219_handle_t handle)
{
    uint16_t cfg;
    esp_err_t err = ina219_read_reg(handle, INA219_REG_CONFIG, &cfg);
    if (err != ESP_OK) return err;

    // clear 3 last bits (MODE) and force POWER_DOWN
    cfg &= ~0x0007; 
    cfg |= INA219_MODE_POWER_DOWN;

    return ina219_write_reg(handle, INA219_REG_CONFIG, cfg);
}

esp_err_t ina219_wake_up(ina219_handle_t handle, ina219_mode_t mode)
{
    uint16_t cfg;
    esp_err_t err = ina219_read_reg(handle, INA219_REG_CONFIG, &cfg);
    if (err != ESP_OK) return err;

    // clear bits and set back to the specified mode
    cfg &= ~0x0007;
    cfg |= mode;

    return ina219_write_reg(handle, INA219_REG_CONFIG, cfg);
}

esp_err_t ina219_get_bus_voltage_V(ina219_handle_t handle, float* voltage_v)
{
    uint16_t raw;
    esp_err_t err = ina219_read_reg(handle, INA219_REG_BUS_VOLT, &raw);
    if (err == ESP_OK) {
        // Data is on bits 3 to 15 (shift right by 3)
        int16_t shifted = (int16_t)(raw >> 3);
        *voltage_v = (float)shifted * INA219_BUS_VOLT_LSB;
    }
    return err;
}

esp_err_t ina219_get_shunt_voltage_mV(ina219_handle_t handle, float* voltage_mv)
{
    uint16_t raw;
    esp_err_t err = ina219_read_reg(handle, INA219_REG_SHUNT_VOLT, &raw);
    if (err == ESP_OK) {
        // Signed value !
        *voltage_mv = (float)((int16_t)raw) * INA219_SHUNT_VOLT_LSB;
    }
    return err;
}

esp_err_t ina219_get_current_mA(ina219_handle_t handle, float* current_ma)
{
    if (handle.current_lsb == 0.0f) return ESP_FAIL; // Oubli de l'appel à ina219_config !

    uint16_t raw;
    esp_err_t err = ina219_read_reg(handle, INA219_REG_CURRENT, &raw);
    if (err == ESP_OK) {
        // Signed value (current can be negative) * LSB (Amps) * 1000 for mA
        *current_ma = (float)((int16_t)raw) * handle.current_lsb * 1000.0f;
    }
    return err;
}

esp_err_t ina219_get_power_mW(ina219_handle_t handle, float* power_mw)
{
    if (handle.power_lsb == 0.0f) return ESP_FAIL;

    uint16_t raw;
    esp_err_t err = ina219_read_reg(handle, INA219_REG_POWER, &raw);
    if (err == ESP_OK) {
        // Power is always positive (unsigned) * LSB (Watts) * 1000 for mW
        *power_mw = (float)raw * handle.power_lsb * 1000.0f;
    }
    return err;
}

esp_err_t ina219_delete(ina219_handle_t handle)
{
    i2c_master_bus_rm_device(handle.dev_handle);
    return ESP_OK;
}
