/*
 * BMP388.h
 *
 *  Created on: Jun 15, 2025
 *      Author: LENOVO
 */

#ifndef INC_BMP388_H_
#define INC_BMP388_H_



#include "main.h"

    struct vehicle_air_data_s {
        uint64_t timestamp;
        uint64_t timestamp_sample;
        uint32_t baro_device_id;
        float baro_alt_meter;
        float baro_pressure_pa;
        float ambient_temperature;
        float rho;
        uint8_t temperature_source;
        uint8_t calibration_count;
        uint8_t _padding0[2];
    };

    struct OffsetData {
        float pressure = 0.0f;
        float temperature = 0.0f;
    };

class BMP388 {
public:
    BMP388(I2C_HandleTypeDef* hi2c, uint8_t address = 0x76);
    bool init();
    void readSensor(float& pressure, float& temperature);
    uint8_t read8(uint8_t reg);
    struct CalibData {
        float par_t1, par_t2, par_t3;
        float par_p1, par_p2, par_p3, par_p4;
        float par_p5, par_p6, par_p7, par_p8, par_p9, par_p10, par_p11;
    } _calib;
    void debugCalibrationToArray(float* arr);
    uint16_t read16(uint8_t reg);
    uint32_t read24(uint8_t reg);
    float compensateTemperature(int32_t adc_temp);
    float compensatePressure(int32_t adc_press);
    void computeAirData(vehicle_air_data_s& out);
    void calibrateOffset(int samples);
private:
    I2C_HandleTypeDef* _hi2c;
    uint8_t _addr;

    // Các hệ số hiệu chỉnh từ EEPROM

    float _t_lin = 0;

    bool readCalibrationData();

    void write8(uint8_t reg, uint8_t value);

    OffsetData _offset;
};




#endif /* INC_BMP388_H_ */
