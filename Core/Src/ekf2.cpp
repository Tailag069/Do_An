/*
 * ekf2.cpp
 *
 *  Created on: Jun 29, 2025
 *      Author: LENOVO
 */


#include "ekf2.h"

extern uint64_t micros();
extern imuSample imu_data_main;
extern vehicle_air_data_s air_data1;
extern gps_message gps_msg1;
extern magSample mag_data1;
extern Eulerf angle;
char uart_buf2[128];
int len2;
EKF2::EKF2()
{
//		_ekf._params.imu_pos_body=Vector3f(0,0,0);
		_ekf.set_min_required_gps_health_time(1000000);
	    double latitude  = 21.0278;     // ví dụ: 21.0278
	    double longitude = 105.8342;    // ví dụ: 105.8342
	    float altitude   = 0;
		_ekf.setEkfGlobalOrigin(latitude, longitude, altitude);
//		_params.mag_fusion_type=2;

}

EKF2::~EKF2()
{
    // Nếu không cần giải phóng tài nguyên gì đặc biệt thì để trống
}
void EKF2::Run(){

	hrt_abstime imu_dt = 0; // for tracking time slip later
	//Kiểm tra chân dữ liệu IMU
	if(1){
		conv_imu_sample();
		// integrate time to monitor time slippage
		if (_start_time_us > 0) {
			_integrated_time_us += imu_data_main.delta_vel_dt;
			_last_time_slip_us = (imu_data_main.time_us - _start_time_us) - _integrated_time_us;

		} else {
			_start_time_us = imu_data_main.time_us;
			_last_time_slip_us = 0;
		}

	}
	// ekf2_timestamps (using 0.1 ms relative timestamps)
	ekf2_timestamps_s ekf2_timestamps {
		.timestamp = micros(),
		.airspeed_timestamp_rel = ekf2_timestamps_s::RELATIVE_TIMESTAMP_INVALID,
		.airspeed_validated_timestamp_rel = ekf2_timestamps_s::RELATIVE_TIMESTAMP_INVALID,
		.distance_sensor_timestamp_rel = ekf2_timestamps_s::RELATIVE_TIMESTAMP_INVALID,
		.optical_flow_timestamp_rel = ekf2_timestamps_s::RELATIVE_TIMESTAMP_INVALID,
		.vehicle_air_data_timestamp_rel = ekf2_timestamps_s::RELATIVE_TIMESTAMP_INVALID,
		.vehicle_magnetometer_timestamp_rel = ekf2_timestamps_s::RELATIVE_TIMESTAMP_INVALID,
		.visual_odometry_timestamp_rel = ekf2_timestamps_s::RELATIVE_TIMESTAMP_INVALID,
	};
//	UpdateBaroSample(ekf2_timestamps);
	UpdateGpsSample(ekf2_timestamps);
//	UpdateMagSample(ekf2_timestamps);
	const auto flags = _ekf.control_status_flags();

	if (_ekf.update()){
//		const matrix::Vector3f position = _ekf.getPosition();  // Lấy vị trí (X, Y, Z)

//		const matrix::Vector3f velocity = _ekf.getVelocity();  // Lấy vận tốc (X, Y, Z)
		const matrix::Quatf attitude = _ekf.getQuaternion();   // Lấy tư thế (quaternion)
//		matrix::Eulerf angle(attitude);
//		  len2 = snprintf(uart_buf2, sizeof(uart_buf2),
//						 "quat_nominal: %.6f %.6f %.6f %.6f\r\n", attitude(0), attitude(1), attitude(2), attitude(3));
//		  HAL_UART_Transmit(&huart4, (uint8_t*)uart_buf2, len2, HAL_MAX_DELAY);
		//Ghi vào trong thẻ nhớ hoặc flash
	}

}


void EKF2::conv_imu_sample() {
	imuSample imu_sample_new{};
	imu_sample_new.time_us = imu_data_main.time_us;
	imu_sample_new.delta_ang = imu_data_main.delta_ang;
	imu_sample_new.delta_ang_dt = imu_data_main.delta_ang_dt;
	imu_sample_new.delta_vel = imu_data_main.delta_vel;
	imu_sample_new.delta_vel_dt = imu_data_main.delta_vel_dt;

	for (int i = 0; i < 3; i++) {
		imu_sample_new.delta_vel_clipping[i] = imu_data_main.delta_vel_clipping[i];
	}
//	  len2 = snprintf(uart_buf2, sizeof(uart_buf2),
//	                 "delta_ang_ekf2: %.6f %.6f %.6f\r\n", imu_sample_new.delta_ang(0), imu_sample_new.delta_ang(1), imu_sample_new.delta_ang(2));
//	  HAL_UART_Transmit(&huart4, (uint8_t*)uart_buf2, len2, HAL_MAX_DELAY);
	_ekf.setIMUData(imu_sample_new);
}

void EKF2::UpdateMagSample(ekf2_timestamps_s &ekf2_timestamps)
{
	magSample mag_sample;
	mag_sample.time_us = mag_data1.time_us;
	mag_sample.mag = mag_data1.mag;

	_ekf.setMagData(mag_sample);
}



void EKF2::UpdateBaroSample(ekf2_timestamps_s &ekf2_timestamps)
{
	baroSample baro_sample;
	baro_sample.time_us = air_data1.timestamp_sample;

	// Chuyển pressure (Pa) sang height (m) theo chuẩn PX4
	// Sử dụng công thức quốc tế:
	// h = (1 - (p/p0)^(0.1903)) * 44330 với p0 = 101325 Pa
	constexpr float sea_level_pressure_pa = 101325.0f;
	baro_sample.hgt = (1.f - powf(air_data1.baro_pressure_pa / sea_level_pressure_pa, 0.1903f)) * 44330.f;
	ekf2_timestamps.vehicle_air_data_timestamp_rel = (int16_t)((int64_t)air_data1.timestamp / 100 -
			(int64_t)ekf2_timestamps.timestamp / 100);
	_ekf.setBaroData(baro_sample);
}



void EKF2::UpdateGpsSample(ekf2_timestamps_s &ekf2_timestamps)
{
	estimator::gps_message gps_msg{};

	gps_msg.time_usec = gps_msg1.time_usec;
	gps_msg.lat = gps_msg1.lat;
	gps_msg.lon = gps_msg1.lon;
	gps_msg.alt = gps_msg1.alt;
	gps_msg.vel_m_s = gps_msg1.vel_m_s;
	gps_msg.eph = gps_msg1.eph;
	gps_msg.epv = gps_msg1.epv;
	gps_msg.sacc = gps_msg1.sacc;
	gps_msg.fix_type = gps_msg1.fix_type;
	gps_msg.nsats = gps_msg1.nsats;

	// Chuyển vào EKF
	_ekf.setGpsData(gps_msg);
}



