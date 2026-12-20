################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/Firmware/board_io.c \
../Core/Src/Firmware/mpu6500.c \
../Core/Src/Firmware/power_manager.c \
../Core/Src/Firmware/uart_comm.c \
../Core/Src/Firmware/watchdog.c 

OBJS += \
./Core/Src/Firmware/board_io.o \
./Core/Src/Firmware/mpu6500.o \
./Core/Src/Firmware/power_manager.o \
./Core/Src/Firmware/uart_comm.o \
./Core/Src/Firmware/watchdog.o 

C_DEPS += \
./Core/Src/Firmware/board_io.d \
./Core/Src/Firmware/mpu6500.d \
./Core/Src/Firmware/power_manager.d \
./Core/Src/Firmware/uart_comm.d \
./Core/Src/Firmware/watchdog.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/Firmware/%.o Core/Src/Firmware/%.su Core/Src/Firmware/%.cyclo: ../Core/Src/Firmware/%.c Core/Src/Firmware/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src-2f-Firmware

clean-Core-2f-Src-2f-Firmware:
	-$(RM) ./Core/Src/Firmware/board_io.cyclo ./Core/Src/Firmware/board_io.d ./Core/Src/Firmware/board_io.o ./Core/Src/Firmware/board_io.su ./Core/Src/Firmware/mpu6500.cyclo ./Core/Src/Firmware/mpu6500.d ./Core/Src/Firmware/mpu6500.o ./Core/Src/Firmware/mpu6500.su ./Core/Src/Firmware/power_manager.cyclo ./Core/Src/Firmware/power_manager.d ./Core/Src/Firmware/power_manager.o ./Core/Src/Firmware/power_manager.su ./Core/Src/Firmware/uart_comm.cyclo ./Core/Src/Firmware/uart_comm.d ./Core/Src/Firmware/uart_comm.o ./Core/Src/Firmware/uart_comm.su ./Core/Src/Firmware/watchdog.cyclo ./Core/Src/Firmware/watchdog.d ./Core/Src/Firmware/watchdog.o ./Core/Src/Firmware/watchdog.su

.PHONY: clean-Core-2f-Src-2f-Firmware

