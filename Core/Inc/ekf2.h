/*
 * ekf2.h
 *
 *  Created on: Jun 29, 2025
 *      Author: LENOVO
 */

#ifndef INC_EKF2_H_
#define INC_EKF2_H_

#include "PX4-ECL-master/EKF/ekf.h"
#include "PX4-ECL-master/matrix/matrix/Matrix.hpp"
#include "Time.h"
#include "PX4-ECL-master/EKF/common.h"
#include "main.h"
#include "ICM42688.h"
#include "BMP388.h"
#include "BMM150.h"
#include "GPS.h"

extern I2C_HandleTypeDef hi2c1;
extern SPI_HandleTypeDef hspi1;
extern UART_HandleTypeDef huart4;


class EKF2
{
public:
	EKF2();
	~EKF2();
	void Run();
	matrix::Quatf getQuaternion() const;
private:
	void conv_imu_sample();
	void UpdateBaroSample(ekf2_timestamps_s &ekf2_timestamps);
	//GPS
	float altEllipsoidToAmsl(float ellipsoid_alt) const;
	float altAmslToEllipsoid(float amsl_alt) const;
	void UpdateGpsSample(ekf2_timestamps_s &ekf2_timestamps);
	//Mag
	void UpdateMagSample(ekf2_timestamps_s &ekf2_timestamps);
	//Calibrate
	struct InFlightCalibration {
		hrt_abstime last_us{0};         ///< last time the EKF was operating a mode that estimates accelerometer biases (uSec)
		hrt_abstime total_time_us{0};   ///< accumulated calibration time since the last save
		matrix::Vector3f bias{};
		bool cal_available{false};      ///< true when an unsaved valid calibration for the XYZ accelerometer bias is available
	};
	struct CalibrationData {
	    Vector3f accel_offset;
	    Vector3f gyro_offset;
	};
	void UpdateCalibration(const hrt_abstime &timestamp, InFlightCalibration &cal, const matrix::Vector3f &bias,
			       const matrix::Vector3f &bias_variance, float bias_limit, bool bias_valid, bool learning_valid);
	void UpdateAccelCalibration(const hrt_abstime &timestamp);
	void UpdateGyroCalibration(const hrt_abstime &timestamp);
	void UpdateMagCalibration(const hrt_abstime &timestamp);



	//Parameters_sensor
	// time slip monitoring
	uint64_t _integrated_time_us = 0;	///< integral of gyro delta time from start (uSec)
	uint64_t _start_time_us = 0;		///< system time at EKF start (uSec)
	int64_t _last_time_slip_us = 0;		///< Last time slip (uSec)

    CalibrationData _calib;                             // Dữ liệu hiệu chuẩn


	InFlightCalibration _accel_cal{};
	InFlightCalibration _gyro_cal{};

	uint8_t _accel_calibration_count{0};
	uint8_t _gyro_calibration_count{0};

	uint32_t _device_id_accel{0};
	uint32_t _device_id_gyro{0};

	Vector3f _last_accel_bias_published{};
	Vector3f _last_gyro_bias_published{};


	//mag
	uint32_t _device_id_mag {0};

	// Used to control saving of mag declination to be used on next startup
	bool _mag_decl_saved = false;	///< true when the magnetic declination has been saved

	InFlightCalibration _mag_cal{};
	uint8_t _mag_calibration_count{0};


	//Baro
	uint8_t _baro_calibration_count {0};
	uint32_t _device_id_baro{0};

	//GPS
	uint64_t _last_geoid_height_update_us{0};
	static constexpr float kGeoidHeightLpfTimeConstant = 10.f;
	AlphaFilter<float> _geoid_height_lpf;  ///< height offset between AMSL and ellipsoid


	parameters _params;
	Ekf _ekf;
	 uint16_t cnt;
};
#endif /* INC_EKF2_H_ */
