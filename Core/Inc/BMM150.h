/*
 * BMM150.h
 *
 *  Created on: Jun 15, 2025
 *      Author: LENOVO
 */

#ifndef INC_BMM150_H_
#define INC_BMM150_H_
#include "main.h"




class BMM150 {
public:
    BMM150(I2C_HandleTypeDef* hi2c, uint8_t addr = 0x20);
    bool init();
    bool readMag(int16_t& x, int16_t& y, int16_t& z);
    void calibrate(int samples);
    const int16_t& offsetX() const { return _offset_x; }
    const int16_t& offsetY() const { return _offset_y; }
    const int16_t& offsetZ() const { return _offset_z; }
private:
    I2C_HandleTypeDef* _hi2c;
    uint8_t _addr;

    uint8_t read8(uint8_t reg);
    void write8(uint8_t reg, uint8_t val);
    bool softReset();
    void setPowerMode();
    void setOpMode();
    int16_t _offset_x = 0;
    int16_t _offset_y = 0;
    int16_t _offset_z = 0;
};




#endif /* INC_BMM150_H_ */
