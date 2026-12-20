# FLEXCARE STM32F446RE - Codespaces build
# Separate from the STM32CubeIDE-generated lowercase makefile.

PROJECT = ACC
BUILD_DIR = build-codespaces

PREFIX = arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

CPU = -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb

DEFINES = \
-DDEBUG \
-DUSE_HAL_DRIVER \
-DSTM32F446xx

INCLUDES = \
-ICore/Inc \
-ICore/Inc/Firmware \
-ICore/Inc/Software \
-IDrivers/STM32F4xx_HAL_Driver/Inc \
-IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
-IDrivers/CMSIS/Include \
-IMiddlewares/Third_Party/FreeRTOS/Source/include \
-IMiddlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 \
-IMiddlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F

CFLAGS = $(CPU) -std=gnu11 -Og -g3 \
-Wall -Wextra \
-ffunction-sections -fdata-sections \
-fno-common \
-MMD -MP \
$(DEFINES) $(INCLUDES)

ASFLAGS = $(CPU) -g3 $(DEFINES) $(INCLUDES)

LDFLAGS = $(CPU) \
-TSTM32F446RETX_FLASH.ld \
-Wl,--gc-sections \
-Wl,-Map=$(BUILD_DIR)/$(PROJECT).map \
-Wl,--print-memory-usage \
--specs=nano.specs \
--specs=nosys.specs

LIBS = -Wl,--start-group -lc -lm -lgcc -lnosys -Wl,--end-group

# Application sources
APP_SOURCES = \
$(wildcard Core/Src/*.c) \
$(wildcard Core/Src/Firmware/*.c) \
$(wildcard Core/Src/Software/*.c)

# STM32 HAL sources
HAL_SOURCES = $(wildcard Drivers/STM32F4xx_HAL_Driver/Src/*.c)

# FreeRTOS kernel and CMSIS-RTOS2
FREERTOS_SOURCES = \
Middlewares/Third_Party/FreeRTOS/Source/tasks.c \
Middlewares/Third_Party/FreeRTOS/Source/queue.c \
Middlewares/Third_Party/FreeRTOS/Source/list.c \
Middlewares/Third_Party/FreeRTOS/Source/timers.c \
Middlewares/Third_Party/FreeRTOS/Source/event_groups.c \
Middlewares/Third_Party/FreeRTOS/Source/stream_buffer.c \
Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2/cmsis_os2.c \
Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F/port.c \
Middlewares/Third_Party/FreeRTOS/Source/portable/MemMang/heap_4.c

C_SOURCES = $(APP_SOURCES) $(HAL_SOURCES) $(FREERTOS_SOURCES)

ASM_SOURCES = Core/Startup/startup_stm32f446retx.s

OBJECTS = \
$(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SOURCES)) \
$(patsubst %.s,$(BUILD_DIR)/%.o,$(ASM_SOURCES))

DEPS = $(OBJECTS:.o=.d)

.PHONY: all clean info

all: $(BUILD_DIR)/$(PROJECT).elf \
     $(BUILD_DIR)/$(PROJECT).hex \
     $(BUILD_DIR)/$(PROJECT).bin
	@echo ""
	@echo "Build completed."
	@$(SIZE) $(BUILD_DIR)/$(PROJECT).elf

$(BUILD_DIR)/$(PROJECT).elf: $(OBJECTS) STM32F446RETX_FLASH.ld
	$(CC) $(LDFLAGS) $(OBJECTS) $(LIBS) -o $@

$(BUILD_DIR)/$(PROJECT).hex: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/$(PROJECT).bin: $(BUILD_DIR)/$(PROJECT).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -x assembler-with-cpp -c $< -o $@

info:
	@echo "Application sources: $(words $(APP_SOURCES))"
	@echo "HAL sources:         $(words $(HAL_SOURCES))"
	@echo "FreeRTOS sources:    $(words $(FREERTOS_SOURCES))"
	@echo "Assembly sources:    $(words $(ASM_SOURCES))"
	@echo "Total objects:       $(words $(OBJECTS))"

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)


# ==========================================================
# FLEXCARE UNIT TESTS, COVERAGE AND STATIC ANALYSIS
# ==========================================================

TEST_BUILD_DIR = build-tests
TEST_CMAKE = cmake
CTEST = ctest

MISRA_ADDON = /usr/lib/x86_64-linux-gnu/cppcheck/addons/misra.py

.PHONY: test-build gtest coverage cppcheck misra test-all

# Build Google Tests
test-build:
	$(TEST_CMAKE) -S Tests -B $(TEST_BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	$(TEST_CMAKE) --build $(TEST_BUILD_DIR) -j2

# Run Google Tests
gtest: test-build
	$(CTEST) --test-dir $(TEST_BUILD_DIR) --output-on-failure

# Generate HTML coverage report
coverage: gtest
	mkdir -p Reports
	find build build-codespaces -name '*.gcda' -delete 2>/dev/null || true
	gcovr --root . --object-directory $(TEST_BUILD_DIR) \
		--filter '.*Core/Src/(Firmware|Software)/.*' \
		--html-details Reports/gtest_coverage.html \
		--print-summary

# Cppcheck static analysis
cppcheck:
	mkdir -p Reports
	cppcheck --enable=warning,performance,portability \
		--inline-suppr \
		--suppress=missingIncludeSystem \
		-i Middlewares \
		-i Drivers \
		-i build \
		-i build-codespaces \
		-i $(TEST_BUILD_DIR) \
		--error-exitcode=0 \
		Core/Src Core/Inc \
		> Reports/cppcheck_firmware.txt 2>&1
	@echo "Cppcheck report: Reports/cppcheck_firmware.txt"

# MISRA-C static analysis
misra:
	mkdir -p Reports
	cppcheck \
		--addon=$(MISRA_ADDON) \
		--enable=warning,performance,portability \
		--std=c11 \
		-DDEBUG \
		-DUSE_HAL_DRIVER \
		-DSTM32F446xx \
		-D__GNUC__=13 \
		--inline-suppr \
		--suppress=missingIncludeSystem \
		--suppress=comparePointers:Drivers/CMSIS/Include/cmsis_gcc.h \
		-ICore/Inc \
		-ICore/Inc/Firmware \
		-ICore/Inc/Software \
		-IDrivers/STM32F4xx_HAL_Driver/Inc \
		-IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
		-IDrivers/CMSIS/Include \
		-IMiddlewares/Third_Party/FreeRTOS/Source/include \
		-IMiddlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 \
		-IMiddlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F \
		-i Middlewares \
		-i Drivers \
		-i build \
		-i build-codespaces \
		-i $(TEST_BUILD_DIR) \
		--error-exitcode=0 \
		Core/Src Core/Inc \
		> Reports/misra_report.txt 2>&1
	@echo "MISRA report: Reports/misra_report.txt"

# Run complete software testing
test-all: coverage cppcheck misra
	@echo ""
	@echo "=========================================="
	@echo " FLEXCARE SOFTWARE TESTING COMPLETED"
	@echo "=========================================="
	@echo "Google Test : CTest"
	@echo "Coverage    : Reports/gtest_coverage.html"
	@echo "Cppcheck    : Reports/cppcheck_firmware.txt"
	@echo "MISRA       : Reports/misra_report.txt"
	@echo "=========================================="