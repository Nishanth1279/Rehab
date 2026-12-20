################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/Software/ble_link.c \
../Core/Src/Software/exercise_config.c \
../Core/Src/Software/exercise_logic.c \
../Core/Src/Software/sensor_processing.c 

OBJS += \
./Core/Src/Software/ble_link.o \
./Core/Src/Software/exercise_config.o \
./Core/Src/Software/exercise_logic.o \
./Core/Src/Software/sensor_processing.o 

C_DEPS += \
./Core/Src/Software/ble_link.d \
./Core/Src/Software/exercise_config.d \
./Core/Src/Software/exercise_logic.d \
./Core/Src/Software/sensor_processing.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/Software/%.o Core/Src/Software/%.su Core/Src/Software/%.cyclo: ../Core/Src/Software/%.c Core/Src/Software/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src-2f-Software

clean-Core-2f-Src-2f-Software:
	-$(RM) ./Core/Src/Software/ble_link.cyclo ./Core/Src/Software/ble_link.d ./Core/Src/Software/ble_link.o ./Core/Src/Software/ble_link.su ./Core/Src/Software/exercise_config.cyclo ./Core/Src/Software/exercise_config.d ./Core/Src/Software/exercise_config.o ./Core/Src/Software/exercise_config.su ./Core/Src/Software/exercise_logic.cyclo ./Core/Src/Software/exercise_logic.d ./Core/Src/Software/exercise_logic.o ./Core/Src/Software/exercise_logic.su ./Core/Src/Software/sensor_processing.cyclo ./Core/Src/Software/sensor_processing.d ./Core/Src/Software/sensor_processing.o ./Core/Src/Software/sensor_processing.su

.PHONY: clean-Core-2f-Src-2f-Software

