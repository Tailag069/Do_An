#include "BMP388.h"
#include <cmath>
#include <cstring>

#define CHIP_ID_REG        0x00
#define EXPECTED_CHIP_ID   0x50
#define TEMP_DATA_REG      0x07
#define PRESS_DATA_REG     0x04
#define CALIB_DATA_START   0x31
#define CALIB_DATA_LENGTH  21
#define PWR_CTRL_REG       0x1B
#define OSR_REG            0x1C
#define CONFIG_REG         0x1D



BMP388::BMP388(I2C_HandleTypeDef* hi2c, uint8_t address)
    : _hi2c(hi2c), _addr(address << 1), _offset{} {}

bool BMP388::init() {
    if (read8(CHIP_ID_REG) != EXPECTED_CHIP_ID) return false;
    write8(0x7E, 0xB6);  // Soft reset
    HAL_Delay(10);
    if (!readCalibrationData()) return false;
    write8(OSR_REG, 0x03);     // oversampling x4
    write8(CONFIG_REG, 0x03);  // filter config
    write8(PWR_CTRL_REG, 0x33); // enable pressure and temperature
    HAL_Delay(10);
    return true;
}

void BMP388::readSensor(float& pressure, float& temperature) {
    uint32_t raw_temp = read24(TEMP_DATA_REG);
    uint32_t raw_press = read24(PRESS_DATA_REG);

//    int32_t adc_temp = static_cast<int32_t>(raw_temp >> 4);
//    int32_t adc_press = static_cast<int32_t>(raw_press >> 4);
    int32_t adc_temp = raw_temp;
    int32_t adc_press = raw_press;
    temperature = compensateTemperature(adc_temp);
    pressure = compensatePressure(adc_press);
}

bool BMP388::readCalibrationData() {
    uint8_t buffer[CALIB_DATA_LENGTH];
    if (HAL_I2C_Mem_Read(_hi2c, _addr, CALIB_DATA_START, 1, buffer, CALIB_DATA_LENGTH, HAL_MAX_DELAY) != HAL_OK)
        return false;

    uint16_t par_t1 = (uint16_t)(buffer[1] << 8 | buffer[0]);
    uint16_t par_t2 = (uint16_t)(buffer[3] << 8 | buffer[2]);
    int8_t  par_t3 = buffer[4];
    int16_t par_p1 = (int16_t)(buffer[6] << 8 | buffer[5]);
    int16_t par_p2 = (int16_t)(buffer[8] << 8 | buffer[7]);
    int8_t  par_p3 = buffer[9];
    int8_t  par_p4 = buffer[10];
    uint16_t par_p5 = (uint16_t)(buffer[12] << 8 | buffer[11]);
    uint16_t par_p6 = (uint16_t)(buffer[14] << 8 | buffer[13]);
    int8_t  par_p7 = buffer[15];
    int8_t  par_p8 = buffer[16];
    int16_t par_p9 = (int16_t)(buffer[18] << 8 | buffer[17]);
    int8_t  par_p10 = buffer[19];
    int8_t  par_p11 = buffer[20];

    _calib.par_t1 = par_t1 / 0.00390625f;
    _calib.par_t2 = par_t2 / 1073741824.f;
    _calib.par_t3 = par_t3 / 281474976710656.f;
    _calib.par_p1 = (par_p1 - 16384) / 1048576.f;
    _calib.par_p2 = (par_p2 - 16384) / 536870912.f;
    _calib.par_p3 = par_p3 / 4294967296.f;
    _calib.par_p4 = par_p4 / 137438953472.f;
    _calib.par_p5 = par_p5 /  0.125f;
    _calib.par_p6 = par_p6 / 64.f;
    _calib.par_p7 = par_p7 / 256.f;
    _calib.par_p8 = par_p8 / 32768.f;
    _calib.par_p9 = par_p9 / 281474976710656.f;
    _calib.par_p10 = par_p10 / 281474976710656.f;
    _calib.par_p11 = par_p11 / 36893488147419103232.f;

    return true;
}

float BMP388::compensateTemperature(int32_t adc_temp) {
    float partial_data1 = (adc_temp - _calib.par_t1);
    float partial_data2 = partial_data1 * _calib.par_t2;
    _t_lin = partial_data2 + (partial_data1 * partial_data1) * _calib.par_t3;
    return _t_lin;
}

float BMP388::compensatePressure(int32_t adc_press) {
    float comp_press;
    float partial_data1, partial_data2, partial_data3, partial_data4, partial_out1, partial_out2;

    partial_data1 = _calib.par_p6 * _t_lin;
    partial_data2 = _calib.par_p7 * _t_lin * _t_lin;
    partial_data3 = _calib.par_p8 * _t_lin * _t_lin * _t_lin;
    partial_out1 = _calib.par_p5 + partial_data1 + partial_data2 + partial_data3;

    partial_data1 = _calib.par_p2 * _t_lin;
    partial_data2 = _calib.par_p3 * _t_lin * _t_lin;
    partial_data3 = _calib.par_p4 * _t_lin * _t_lin * _t_lin;
    partial_out2 = (float)adc_press * (_calib.par_p1 + partial_data1 + partial_data2 + partial_data3);

    partial_data1 = (float)adc_press * (float)adc_press;
    partial_data2 = _calib.par_p9 + _calib.par_p10 * _t_lin;
    partial_data3 = partial_data1 * partial_data2;
    partial_data4 = partial_data3 + ((float)adc_press * adc_press * adc_press) * _calib.par_p11;

    comp_press = partial_out1 + partial_out2 + partial_data4;

    return comp_press/100;
}

uint8_t BMP388::read8(uint8_t reg) {
    uint8_t val;
    HAL_I2C_Mem_Read(_hi2c, _addr, reg, 1, &val, 1, HAL_MAX_DELAY);
    return val;
}

uint32_t BMP388::read24(uint8_t reg) {
    uint8_t buf[3];
    HAL_I2C_Mem_Read(_hi2c, _addr, reg, 1, buf, 3, HAL_MAX_DELAY);
    return (uint32_t)(buf[2] << 16 | buf[1] << 8 | buf[0]);
}

void BMP388::write8(uint8_t reg, uint8_t value) {
    HAL_I2C_Mem_Write(_hi2c, _addr, reg, 1, &value, 1, HAL_MAX_DELAY);
}

void BMP388::calibrateOffset(int samples) {
    float sum_temp = 0.0f, sum_press = 0.0f;
    for (int i = 0; i < samples; ++i) {
        float dummy_pressure, dummy_temp;
        readSensor(dummy_pressure, dummy_temp);
        sum_press += dummy_pressure;
        sum_temp += dummy_temp;
    }
    _offset.pressure = sum_press / samples;
    _offset.temperature = sum_temp / samples;
}
