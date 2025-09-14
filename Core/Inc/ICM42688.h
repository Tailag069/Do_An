/*
 * ICM42688.h
 *
 *  Created on: Jun 15, 2025
 *      Author: LENOVO
 */

#ifndef INC_ICM42688_H_
#define INC_ICM42688_H_
#pragma once
#include "main.h"
#include "PX4-ECL-master/matrix/matrix/Vector3.hpp"
#include "PX4-ECL-master/EKF/common.h"


using matrix::Vector3f;



/**
 * @brief Struct lưu dữ liệu hiệu chuẩn cảm biến
 */
struct CalibrationData {
    Vector3f accel_offset;
    Vector3f gyro_offset;
};



/**
 * @brief Thư viện điều khiển IMU ICM42688-P dùng SPI
 */
class ICM42688 {
public:
    ICM42688(SPI_HandleTypeDef* hspi, GPIO_TypeDef* cs_port, uint16_t cs_pin);

    bool init();                                        // Khởi tạo cảm biến
    uint8_t readWhoAmI();                               // Đọc ID cảm biến
    void readGyro(int16_t& gx, int16_t& gy, int16_t& gz);  // Đọc dữ liệu Gyro
    void readAccel(int16_t& ax, int16_t& ay, int16_t& az); // Đọc dữ liệu Accel

    uint8_t readRegister(uint8_t reg);
    void writeRegister(uint8_t reg, uint8_t data);

//    void readSample(imuSample& sample);                 // Cập nhật dữ liệu vào struct imuSample
    void calibrate(int samples);                        // Hiệu chuẩn offset gyro/accel

                            // Dữ liệu hiệu chuẩn

    const CalibrationData& getCalibration() const { return _calib; }
private:
    SPI_HandleTypeDef* _hspi;
    GPIO_TypeDef* _cs_port;
    uint16_t _cs_pin;

    CalibrationData _calib;
    void csLow();
    void csHigh();
};

#endif /* INC_ICM42688_H_ */
