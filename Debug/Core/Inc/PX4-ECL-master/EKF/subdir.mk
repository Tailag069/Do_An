################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (10.3-2021.10)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../Core/Inc/PX4-ECL-master/EKF/EKFGSF_yaw.cpp \
../Core/Inc/PX4-ECL-master/EKF/airspeed_fusion.cpp \
../Core/Inc/PX4-ECL-master/EKF/control.cpp \
../Core/Inc/PX4-ECL-master/EKF/covariance.cpp \
../Core/Inc/PX4-ECL-master/EKF/drag_fusion.cpp \
../Core/Inc/PX4-ECL-master/EKF/ekf.cpp \
../Core/Inc/PX4-ECL-master/EKF/ekf_helper.cpp \
../Core/Inc/PX4-ECL-master/EKF/estimator_interface.cpp \
../Core/Inc/PX4-ECL-master/EKF/gps_checks.cpp \
../Core/Inc/PX4-ECL-master/EKF/gps_yaw_fusion.cpp \
../Core/Inc/PX4-ECL-master/EKF/imu_down_sampler.cpp \
../Core/Inc/PX4-ECL-master/EKF/mag_control.cpp \
../Core/Inc/PX4-ECL-master/EKF/mag_fusion.cpp \
../Core/Inc/PX4-ECL-master/EKF/optflow_fusion.cpp \
../Core/Inc/PX4-ECL-master/EKF/sensor_range_finder.cpp \
../Core/Inc/PX4-ECL-master/EKF/sideslip_fusion.cpp \
../Core/Inc/PX4-ECL-master/EKF/terrain_estimator.cpp \
../Core/Inc/PX4-ECL-master/EKF/utils.cpp \
../Core/Inc/PX4-ECL-master/EKF/vel_pos_fusion.cpp 

OBJS += \
./Core/Inc/PX4-ECL-master/EKF/EKFGSF_yaw.o \
./Core/Inc/PX4-ECL-master/EKF/airspeed_fusion.o \
./Core/Inc/PX4-ECL-master/EKF/control.o \
./Core/Inc/PX4-ECL-master/EKF/covariance.o \
./Core/Inc/PX4-ECL-master/EKF/drag_fusion.o \
./Core/Inc/PX4-ECL-master/EKF/ekf.o \
./Core/Inc/PX4-ECL-master/EKF/ekf_helper.o \
./Core/Inc/PX4-ECL-master/EKF/estimator_interface.o \
./Core/Inc/PX4-ECL-master/EKF/gps_checks.o \
./Core/Inc/PX4-ECL-master/EKF/gps_yaw_fusion.o \
./Core/Inc/PX4-ECL-master/EKF/imu_down_sampler.o \
./Core/Inc/PX4-ECL-master/EKF/mag_control.o \
./Core/Inc/PX4-ECL-master/EKF/mag_fusion.o \
./Core/Inc/PX4-ECL-master/EKF/optflow_fusion.o \
./Core/Inc/PX4-ECL-master/EKF/sensor_range_finder.o \
./Core/Inc/PX4-ECL-master/EKF/sideslip_fusion.o \
./Core/Inc/PX4-ECL-master/EKF/terrain_estimator.o \
./Core/Inc/PX4-ECL-master/EKF/utils.o \
./Core/Inc/PX4-ECL-master/EKF/vel_pos_fusion.o 

CPP_DEPS += \
./Core/Inc/PX4-ECL-master/EKF/EKFGSF_yaw.d \
./Core/Inc/PX4-ECL-master/EKF/airspeed_fusion.d \
./Core/Inc/PX4-ECL-master/EKF/control.d \
./Core/Inc/PX4-ECL-master/EKF/covariance.d \
./Core/Inc/PX4-ECL-master/EKF/drag_fusion.d \
./Core/Inc/PX4-ECL-master/EKF/ekf.d \
./Core/Inc/PX4-ECL-master/EKF/ekf_helper.d \
./Core/Inc/PX4-ECL-master/EKF/estimator_interface.d \
./Core/Inc/PX4-ECL-master/EKF/gps_checks.d \
./Core/Inc/PX4-ECL-master/EKF/gps_yaw_fusion.d \
./Core/Inc/PX4-ECL-master/EKF/imu_down_sampler.d \
./Core/Inc/PX4-ECL-master/EKF/mag_control.d \
./Core/Inc/PX4-ECL-master/EKF/mag_fusion.d \
./Core/Inc/PX4-ECL-master/EKF/optflow_fusion.d \
./Core/Inc/PX4-ECL-master/EKF/sensor_range_finder.d \
./Core/Inc/PX4-ECL-master/EKF/sideslip_fusion.d \
./Core/Inc/PX4-ECL-master/EKF/terrain_estimator.d \
./Core/Inc/PX4-ECL-master/EKF/utils.d \
./Core/Inc/PX4-ECL-master/EKF/vel_pos_fusion.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Inc/PX4-ECL-master/EKF/%.o Core/Inc/PX4-ECL-master/EKF/%.su: ../Core/Inc/PX4-ECL-master/EKF/%.cpp Core/Inc/PX4-ECL-master/EKF/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m7 -std=gnu++14 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32H743xx -c -I../Core/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32H7xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Inc-2f-PX4-2d-ECL-2d-master-2f-EKF

clean-Core-2f-Inc-2f-PX4-2d-ECL-2d-master-2f-EKF:
	-$(RM) ./Core/Inc/PX4-ECL-master/EKF/EKFGSF_yaw.d ./Core/Inc/PX4-ECL-master/EKF/EKFGSF_yaw.o ./Core/Inc/PX4-ECL-master/EKF/EKFGSF_yaw.su ./Core/Inc/PX4-ECL-master/EKF/airspeed_fusion.d ./Core/Inc/PX4-ECL-master/EKF/airspeed_fusion.o ./Core/Inc/PX4-ECL-master/EKF/airspeed_fusion.su ./Core/Inc/PX4-ECL-master/EKF/control.d ./Core/Inc/PX4-ECL-master/EKF/control.o ./Core/Inc/PX4-ECL-master/EKF/control.su ./Core/Inc/PX4-ECL-master/EKF/covariance.d ./Core/Inc/PX4-ECL-master/EKF/covariance.o ./Core/Inc/PX4-ECL-master/EKF/covariance.su ./Core/Inc/PX4-ECL-master/EKF/drag_fusion.d ./Core/Inc/PX4-ECL-master/EKF/drag_fusion.o ./Core/Inc/PX4-ECL-master/EKF/drag_fusion.su ./Core/Inc/PX4-ECL-master/EKF/ekf.d ./Core/Inc/PX4-ECL-master/EKF/ekf.o ./Core/Inc/PX4-ECL-master/EKF/ekf.su ./Core/Inc/PX4-ECL-master/EKF/ekf_helper.d ./Core/Inc/PX4-ECL-master/EKF/ekf_helper.o ./Core/Inc/PX4-ECL-master/EKF/ekf_helper.su ./Core/Inc/PX4-ECL-master/EKF/estimator_interface.d ./Core/Inc/PX4-ECL-master/EKF/estimator_interface.o ./Core/Inc/PX4-ECL-master/EKF/estimator_interface.su ./Core/Inc/PX4-ECL-master/EKF/gps_checks.d ./Core/Inc/PX4-ECL-master/EKF/gps_checks.o ./Core/Inc/PX4-ECL-master/EKF/gps_checks.su ./Core/Inc/PX4-ECL-master/EKF/gps_yaw_fusion.d ./Core/Inc/PX4-ECL-master/EKF/gps_yaw_fusion.o ./Core/Inc/PX4-ECL-master/EKF/gps_yaw_fusion.su ./Core/Inc/PX4-ECL-master/EKF/imu_down_sampler.d ./Core/Inc/PX4-ECL-master/EKF/imu_down_sampler.o ./Core/Inc/PX4-ECL-master/EKF/imu_down_sampler.su ./Core/Inc/PX4-ECL-master/EKF/mag_control.d ./Core/Inc/PX4-ECL-master/EKF/mag_control.o ./Core/Inc/PX4-ECL-master/EKF/mag_control.su ./Core/Inc/PX4-ECL-master/EKF/mag_fusion.d ./Core/Inc/PX4-ECL-master/EKF/mag_fusion.o ./Core/Inc/PX4-ECL-master/EKF/mag_fusion.su ./Core/Inc/PX4-ECL-master/EKF/optflow_fusion.d ./Core/Inc/PX4-ECL-master/EKF/optflow_fusion.o ./Core/Inc/PX4-ECL-master/EKF/optflow_fusion.su ./Core/Inc/PX4-ECL-master/EKF/sensor_range_finder.d ./Core/Inc/PX4-ECL-master/EKF/sensor_range_finder.o ./Core/Inc/PX4-ECL-master/EKF/sensor_range_finder.su ./Core/Inc/PX4-ECL-master/EKF/sideslip_fusion.d ./Core/Inc/PX4-ECL-master/EKF/sideslip_fusion.o ./Core/Inc/PX4-ECL-master/EKF/sideslip_fusion.su ./Core/Inc/PX4-ECL-master/EKF/terrain_estimator.d ./Core/Inc/PX4-ECL-master/EKF/terrain_estimator.o ./Core/Inc/PX4-ECL-master/EKF/terrain_estimator.su ./Core/Inc/PX4-ECL-master/EKF/utils.d ./Core/Inc/PX4-ECL-master/EKF/utils.o ./Core/Inc/PX4-ECL-master/EKF/utils.su ./Core/Inc/PX4-ECL-master/EKF/vel_pos_fusion.d ./Core/Inc/PX4-ECL-master/EKF/vel_pos_fusion.o ./Core/Inc/PX4-ECL-master/EKF/vel_pos_fusion.su

.PHONY: clean-Core-2f-Inc-2f-PX4-2d-ECL-2d-master-2f-EKF

