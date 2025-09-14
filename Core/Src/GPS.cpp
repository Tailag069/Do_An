/*
 * GPS.cpp
 *
 *  Created on: Jun 29, 2025
 *      Author: LENOVO
 */

#include "GPS.h"
#include <cstring>

GPS_M8N::GPS_M8N(UART_HandleTypeDef* huart) : _huart(huart), _rxIndex(0), _dataValid(false) {
    memset(_rxBuffer, 0, sizeof(_rxBuffer));
    memset(&gps_data, 0, sizeof(gps_data_t));
    configureGPS();
}

void GPS_M8N::configureGPS() {
    // UBX-CFG-MSG to set rate for UBX-NAV-PVT (class 0x01, id 0x07) to 1 on current port
    uint8_t cfg_msg[] = {0xB5, 0x62, 0x06, 0x01, 0x03, 0x00, 0x01, 0x07, 0x01, 0x00, 0x00};
    uint8_t ck_a = 0, ck_b = 0;
    for (int i = 2; i < 8; i++) {
        ck_a += cfg_msg[i];
        ck_b += ck_a;
    }
    cfg_msg[9] = ck_a;
    cfg_msg[10] = ck_b;

    HAL_UART_Transmit(_huart, cfg_msg, 11, HAL_MAX_DELAY);
}

void GPS_M8N::pushByte(uint8_t ch) {
    if (_rxIndex >= sizeof(_rxBuffer) - 1) {
        _rxIndex = 0;  // Prevent buffer overflow
    }

    _rxBuffer[_rxIndex++] = ch;

    // Check for complete UBX message (sync chars + minimum length)
    if (_rxIndex >= 8 && _rxBuffer[0] == 0xB5 && _rxBuffer[1] == 0x62) {
        uint16_t payload_len = (_rxBuffer[5] << 8) | _rxBuffer[4];
        if (_rxIndex >= payload_len + 8) {  // Full message received
            if (parseUBX(_rxBuffer, _rxIndex)) {
                _dataValid = true;
            } else {
                _dataValid = false;
            }
            _rxIndex = 0;  // Reset buffer
        }
    }
}

bool GPS_M8N::parseUBX(const uint8_t *buf, uint16_t len) {
    if (len < 8 || buf[0] != 0xB5 || buf[1] != 0x62) return false;

    uint8_t class_id = buf[2];
    uint8_t id = buf[3];
    uint16_t payload_len = (buf[5] << 8) | buf[4];

    if (len != payload_len + 8) return false;

    // Verify checksum
    uint8_t ck_a = 0, ck_b = 0;
    for (uint16_t i = 2; i < payload_len + 6; i++) {
        ck_a += buf[i];
        ck_b += ck_a;
    }
    if (buf[payload_len + 6] != ck_a || buf[payload_len + 7] != ck_b) return false;

    if (class_id == 0x01 && id == 0x07 && payload_len == 92) {  // UBX-NAV-PVT
        gps_data.timestamp = *(uint32_t*)(buf + 6 + 0);  // iTOW ms
        gps_data.fix_type = buf[6 + 32];                 // fixType (0-5)
        gps_data.satellites_used = buf[6 + 44];          // numSV
        gps_data.lon = *(int32_t*)(buf + 6 + 48);        // lon (deg * 1e7)
        gps_data.lat = *(int32_t*)(buf + 6 + 52);        // lat (deg * 1e7)
        gps_data.alt_ellipsoid = *(int32_t*)(buf + 6 + 56);  // height mm
        gps_data.alt = *(int32_t*)(buf + 6 + 60);        // hMSL mm
        gps_data.eph = *(uint32_t*)(buf + 6 + 64);       // hAcc mm
        gps_data.epv = *(uint32_t*)(buf + 6 + 68);       // vAcc mm
        gps_data.vel_ned[0] = *(int32_t*)(buf + 6 + 72) / 10;  // cm/s north
        gps_data.vel_ned[1] = *(int32_t*)(buf + 6 + 76) / 10;  // cm/s east
        gps_data.vel_ned[2] = *(int32_t*)(buf + 6 + 80) / 10;  // cm/s down
        int32_t headMot = *(int32_t*)(buf + 6 + 88);     // heading deg*1e-5
        gps_data.heading = headMot * 1e-5f;
        uint32_t sAcc = *(uint32_t*)(buf + 6 + 92);      // speed acc mm/s
        gps_data.s_variance_m_s = (sAcc / 1000.0f) * (sAcc / 1000.0f);
        uint32_t headAcc = *(uint32_t*)(buf + 6 + 96);   // heading acc deg*1e-5
        gps_data.heading_accuracy = headAcc * 1e-5f;
        float headAcc_rad = gps_data.heading_accuracy * 3.1415926535f / 180.0f;
        gps_data.c_variance_rad = headAcc_rad * headAcc_rad;
        return true;
    }
    return false;
}

bool GPS_M8N::isDataValid() { return _dataValid; }
int32_t GPS_M8N::getLatitude() { return gps_data.lat; }
int32_t GPS_M8N::getLongitude() { return gps_data.lon; }
int32_t GPS_M8N::getAltitude() { return gps_data.alt; }
int32_t GPS_M8N::getAltitudeEllipsoid() { return gps_data.alt_ellipsoid; }
void GPS_M8N::getVelocityNED(int32_t* vel) {
    vel[0] = gps_data.vel_ned[0];
    vel[1] = gps_data.vel_ned[1];
    vel[2] = gps_data.vel_ned[2];
}
uint8_t GPS_M8N::getFixType() { return gps_data.fix_type; }
uint8_t GPS_M8N::getSatellitesUsed() { return gps_data.satellites_used; }
float GPS_M8N::getSpeedVariance() { return gps_data.s_variance_m_s; }
float GPS_M8N::getCourseVariance() { return gps_data.c_variance_rad; }
uint32_t GPS_M8N::getEPH() { return gps_data.eph; }
uint32_t GPS_M8N::getEPV() { return gps_data.epv; }
float GPS_M8N::getHeading() { return gps_data.heading; }
float GPS_M8N::getHeadingAccuracy() { return gps_data.heading_accuracy; }
uint32_t GPS_M8N::getTimestamp() { return gps_data.timestamp; }
