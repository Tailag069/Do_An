/*
 * ICM42688.cpp
 *
 *  Created on: Jun 15, 2025
 *      Author: LENOVO
 */

#include "ICM42688.h"
#include "cmsis_os.h"




#define WHO_AM_I_REG     0x75
#define WHO_AM_I_EXPECTED 0x47  // Giá trị đúng của ICM-42688-P
#define PWR_MGMT0_REG    0x4E
#define ACCEL_DATA_X1    0x1F
#define GYRO_DATA_X1	 0x25



ICM42688::ICM42688(SPI_HandleTypeDef* hspi, GPIO_TypeDef* cs_port, uint16_t cs_pin)
    : _hspi(hspi), _cs_port(cs_port), _cs_pin(cs_pin) {}

void ICM42688::csLow() {
    HAL_GPIO_WritePin(_cs_port, _cs_pin, GPIO_PIN_RESET);
}

void ICM42688::csHigh() {
    HAL_GPIO_WritePin(_cs_port, _cs_pin, GPIO_PIN_SET);
}

uint8_t ICM42688::readRegister(uint8_t reg) {
    uint8_t tx = reg | 0x80;  // Set bit đọc
    uint8_t rx = 0;

    csLow();
    HAL_SPI_Transmit(_hspi, &tx, 1, 100);
    HAL_SPI_Receive(_hspi, &rx, 1, 100);
    csHigh();

    return rx;
}

void ICM42688::writeRegister(uint8_t reg, uint8_t data) {
    uint8_t tx[2] = {reg & 0x7F, data}; // Clear bit 7 để ghi

    csLow();
    HAL_SPI_Transmit(_hspi, tx, 2, HAL_MAX_DELAY);
    csHigh();
}

bool ICM42688::init() {
    writeRegister(PWR_MGMT0_REG, 0x0F);  // Bật Accel và Gyro
    HAL_Delay(50);

    return (readWhoAmI() == WHO_AM_I_EXPECTED);
}

uint8_t ICM42688::readWhoAmI() {
    return readRegister(WHO_AM_I_REG);
}

void ICM42688::readAccel(int16_t& ax, int16_t& ay, int16_t& az) {
    uint8_t buffer[6];
    uint8_t reg = ACCEL_DATA_X1 | 0x80;

    csLow();
    HAL_SPI_Transmit(_hspi, &reg, 1, HAL_MAX_DELAY);
    HAL_SPI_Receive(_hspi, buffer, 6, HAL_MAX_DELAY);
    csHigh();

    ax = (int16_t)((buffer[0] << 8) | buffer[1]);
    ay = (int16_t)((buffer[2] << 8) | buffer[3]);
    az = (int16_t)((buffer[4] << 8) | buffer[5]);
}

void ICM42688::readGyro(int16_t& gx, int16_t& gy, int16_t& gz) {
    uint8_t buffer[6];
    uint8_t reg = GYRO_DATA_X1 | 0x80;  // Bật bit 7 để đọc

    csLow();
    HAL_SPI_Transmit(_hspi, &reg, 1, 100);
    HAL_SPI_Receive(_hspi, buffer, 6, 100);
    csHigh();

    gx = (int16_t)((buffer[0] << 8) | buffer[1]);
    gy = (int16_t)((buffer[2] << 8) | buffer[3]);
    gz = (int16_t)((buffer[4] << 8) | buffer[5]);
}

constexpr float GYRO_SCALE = (3.14159265359f / 180.0f) / 16.4f;  // rad/s
constexpr float ACCEL_SCALE = 9.80665f / 2048.0f;                // m/s²


void ICM42688::calibrate(int samples) {
    Vector3f accel_sum(0.0f, 0.0f, 0.0f);
    Vector3f gyro_sum(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < samples; ++i) {
        int16_t ax, ay, az, gx, gy, gz;
        readAccel(ax, ay, az);
        readGyro(gx, gy, gz);

        accel_sum += Vector3f(ax, ay, az) * ACCEL_SCALE;
        gyro_sum  += Vector3f(gx, gy, gz) * GYRO_SCALE;

        osDelay(10);
    }

    Vector3f accel_avg = accel_sum / samples;

    //Bù trọng lực cho trục Z (do nó đo -9.81 m/s² khi để yên)
    accel_avg(2) -= 9.80665f;

    _calib.accel_offset = accel_avg;
    _calib.gyro_offset = gyro_sum / samples;
}

