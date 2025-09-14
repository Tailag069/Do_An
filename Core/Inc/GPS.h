/*
 * GPS.h
 *
 *  Created on: Jun 29, 2025
 *      Author: LENOVO
 */

#ifndef INC_GPS_H_
#define INC_GPS_H_

#include "main.h"


typedef struct {
    int32_t lat;               // Latitude (deg * 1e7)
    int32_t lon;               // Longitude (deg * 1e7)
    int32_t alt;               // Altitude MSL (mm)
    int32_t alt_ellipsoid;     // Altitude ellipsoid (mm)
    int32_t vel_ned[3];        // Velocity NED: vx (north), vy (east), vz (down) in cm/s
    uint8_t fix_type;          // 0-6: no fix, 2D, 3D, DGPS, RTK float, RTK fixed
    uint8_t satellites_used;   // Number of satellites used
    float s_variance_m_s;      // Speed variance (m/s)
    float c_variance_rad;      // Course (heading) variance (rad)
    uint32_t eph;              // Horizontal position error (mm)
    uint32_t epv;              // Vertical position error (mm)
    float heading;             // Heading (deg)
    float heading_accuracy;    // Heading accuracy (deg)
    uint32_t timestamp;        // Timestamp (ms)
} gps_data_t;

class GPS_M8N {
private:
    UART_HandleTypeDef* _huart;
    uint8_t _rxBuffer[256];
    uint16_t _rxIndex;
    bool _dataValid;
    gps_data_t gps_data;

    void configureGPS();
    bool parseUBX(const uint8_t *buf, uint16_t len);

public:
    GPS_M8N(UART_HandleTypeDef* huart);
    void pushByte(uint8_t ch);
    bool isDataValid();
    int32_t getLatitude();
    int32_t getLongitude();
    int32_t getAltitude();
    int32_t getAltitudeEllipsoid();
    void getVelocityNED(int32_t* vel);
    uint8_t getFixType();
    uint8_t getSatellitesUsed();
    float getSpeedVariance();
    float getCourseVariance();
    uint32_t getEPH();
    uint32_t getEPV();
    float getHeading();
    float getHeadingAccuracy();
    uint32_t getTimestamp();
};


#endif /* INC_GPS_H_ */
