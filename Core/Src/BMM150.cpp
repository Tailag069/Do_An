/*
 * BMM150.cpp
 *
 *  Created on: Jun 15, 2025
 *      Author: LENOVO
 */




#include "BMM150.h"
#include <cmath>

#define CHIP_ID_REG         0x40
#define CHIP_ID_EXPECTED    0x32
#define POWER_CTRL_REG      0x4B
#define OP_MODE_REG         0x4C
#define DATA_X_LSB_REG      0x42

BMM150::BMM150(I2C_HandleTypeDef* hi2c, uint8_t addr)
    : _hi2c(hi2c), _addr(addr) {}

bool BMM150::init() {
    if (read8(CHIP_ID_REG) != CHIP_ID_EXPECTED) return false;
    softReset();
    setPowerMode();
    setOpMode();
    return true;
}

bool BMM150::readMag(int16_t& x, int16_t& y, int16_t& z) {
    uint8_t buf[6];
    if (HAL_I2C_Mem_Read(_hi2c, _addr, DATA_X_LSB_REG, 1, buf, 6, HAL_MAX_DELAY) != HAL_OK) return false;

    // Theo datasheet: 13-bit X/Y, 15-bit Z
    x = ((int16_t)((buf[1] << 5) | (buf[0] >> 3)));
    y = ((int16_t)((buf[3] << 5) | (buf[2] >> 3)));
    z = ((int16_t)((buf[5] << 7) | (buf[4] >> 1)));

    // Sign extension
    if (x > 4095) x -= 8192;
    if (y > 4095) y -= 8192;
    if (z > 16383) z -= 32768;

    return true;
}

uint8_t BMM150::read8(uint8_t reg) {
    uint8_t val;
    HAL_I2C_Mem_Read(_hi2c, _addr, reg, 1, &val, 1, HAL_MAX_DELAY);
    return val;
}

void BMM150::write8(uint8_t reg, uint8_t val) {
    HAL_I2C_Mem_Write(_hi2c, _addr, reg, 1, &val, 1, HAL_MAX_DELAY);
}

bool BMM150::softReset() {
    write8(0x4B, 0x82);
    return true;
}

void BMM150::setPowerMode() {
    write8(POWER_CTRL_REG, 0x01); // Power Control Bit = 1
}

void BMM150::setOpMode() {
    write8(OP_MODE_REG, 0x00); // Normal mode, data rate 10Hz
}

void BMM150::calibrate(int samples) {
    int32_t sum_x = 0, sum_y = 0, sum_z = 0;
    int16_t x, y, z;

    for (int i = 0; i < samples; ++i) {
        if (readMag(x, y, z)) {
            sum_x += x;
            sum_y += y;
            sum_z += z;
        }
    }

    _offset_x = sum_x / samples;
    _offset_y = sum_y / samples;
    _offset_z = sum_z / samples;
}

