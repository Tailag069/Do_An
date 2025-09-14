/*
 * Time.h
 *
 *  Created on: Jun 29, 2025
 *      Author: LENOVO
 */

#ifndef TIME_H_
#define TIME_H_

#include "main.h"



struct ekf2_timestamps_s {
	uint64_t timestamp;
	int16_t airspeed_timestamp_rel;
	int16_t airspeed_validated_timestamp_rel;
	int16_t distance_sensor_timestamp_rel;
	int16_t optical_flow_timestamp_rel;
	int16_t vehicle_air_data_timestamp_rel;
	int16_t vehicle_magnetometer_timestamp_rel;
	int16_t visual_odometry_timestamp_rel;
	uint8_t _padding0[2]; // required for logger


#ifdef __cplusplus
	static constexpr int16_t RELATIVE_TIMESTAMP_INVALID = 32767;
#endif
};

typedef uint64_t	hrt_abstime;

#endif /* TIME_H_ */
