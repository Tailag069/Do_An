################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (10.3-2021.10)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../Core/Inc/PX4-ECL-master/geo_lookup/geo_mag_declination.cpp 

OBJS += \
./Core/Inc/PX4-ECL-master/geo_lookup/geo_mag_declination.o 

CPP_DEPS += \
./Core/Inc/PX4-ECL-master/geo_lookup/geo_mag_declination.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Inc/PX4-ECL-master/geo_lookup/%.o Core/Inc/PX4-ECL-master/geo_lookup/%.su: ../Core/Inc/PX4-ECL-master/geo_lookup/%.cpp Core/Inc/PX4-ECL-master/geo_lookup/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m7 -std=gnu++14 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32H743xx -c -I../Core/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32H7xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -O0 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Inc-2f-PX4-2d-ECL-2d-master-2f-geo_lookup

clean-Core-2f-Inc-2f-PX4-2d-ECL-2d-master-2f-geo_lookup:
	-$(RM) ./Core/Inc/PX4-ECL-master/geo_lookup/geo_mag_declination.d ./Core/Inc/PX4-ECL-master/geo_lookup/geo_mag_declination.o ./Core/Inc/PX4-ECL-master/geo_lookup/geo_mag_declination.su

.PHONY: clean-Core-2f-Inc-2f-PX4-2d-ECL-2d-master-2f-geo_lookup

