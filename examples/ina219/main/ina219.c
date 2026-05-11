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

#include <freertos/FreeRTOS.h>
#include "ina219.h"
#include <stdio.h>

#define I2C_SDA_GPIO GPIO_NUM_9
#define I2C_SCL_GPIO GPIO_NUM_48
#define I2C_HOST I2C_NUM_0

#ifdef __cplusplus
extern "C"
#endif
void app_main(void)
{
    /* I2C CONFIGURATION */

    // i2c bus configuration
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_HOST,               // I2C port number
        .sda_io_num = I2C_SDA_GPIO,         // GPIO number for I2C sda signal
        .scl_io_num = I2C_SCL_GPIO,         // GPIO number for I2C scl signal
        .clk_source = I2C_CLK_SRC_DEFAULT,  // I2C clock source, just use the default
        .glitch_ignore_cnt = 7,             // glitch filter, again, just use the default
        .flags = {
            .enable_internal_pullup = true, // enable internal pullup resistors (oled screen does not have one)
        },
    };

    // Create the i2c bus handle
    i2c_master_bus_handle_t i2c_bus_handle = NULL;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &i2c_bus_handle));

    // Create the INA219 handle
    ina219_handle_t handle;
    ESP_ERROR_CHECK(ina219_create(i2c_bus_handle, INA219_DEFAULT_INFO(), &handle));

    // Configure the INA219 with the default configuration
    ina219_config_t config = INA219_DEFAULT_CONFIG();
    config.max_expected_current_A = 15.0f; // Set max expected current to 15A
    config.shunt_resistor_ohms = 0.002f; // Set shunt resistor value to 2mOhms
    config.bus_voltage_range = INA219_BUS_VOLTAGE_RANGE_16V;
    ESP_ERROR_CHECK(ina219_config(&handle, config));

    ESP_ERROR_CHECK(ina219_wake_up(handle, INA219_MODE_SHUNT_BUS_CONT));
    
    while (true)
    {
        float bus_voltage, shunt_voltage, current, power;
        if (ina219_get_bus_voltage_V(handle, &bus_voltage) == ESP_OK &&
            ina219_get_shunt_voltage_mV(handle, &shunt_voltage) == ESP_OK &&
            ina219_get_current_mA(handle, &current) == ESP_OK &&
            ina219_get_power_mW(handle, &power) == ESP_OK) {
            // Printed values are compatible with Teleport extension :)
            printf(">BusVoltage:%.2f\n>ShuntVoltage:%.2f\n>Current:%.2f\n>Power:%.2f\n", bus_voltage, shunt_voltage, current, power);
        } else {
            printf("Failed to read from INA219\n");
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    // Delete the INA219 handle and free resources
    ESP_ERROR_CHECK(ina219_delete(handle));
}