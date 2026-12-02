################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../framework/hal/peripherals/Source/mik32_hal.c \
../framework/hal/peripherals/Source/mik32_hal_adc.c \
../framework/hal/peripherals/Source/mik32_hal_crc32.c \
../framework/hal/peripherals/Source/mik32_hal_crypto.c \
../framework/hal/peripherals/Source/mik32_hal_dac.c \
../framework/hal/peripherals/Source/mik32_hal_dma.c \
../framework/hal/peripherals/Source/mik32_hal_eeprom.c \
../framework/hal/peripherals/Source/mik32_hal_gpio.c \
../framework/hal/peripherals/Source/mik32_hal_i2c.c \
../framework/hal/peripherals/Source/mik32_hal_irq.c \
../framework/hal/peripherals/Source/mik32_hal_otp.c \
../framework/hal/peripherals/Source/mik32_hal_pcc.c \
../framework/hal/peripherals/Source/mik32_hal_rtc.c \
../framework/hal/peripherals/Source/mik32_hal_spi.c \
../framework/hal/peripherals/Source/mik32_hal_spifi.c \
../framework/hal/peripherals/Source/mik32_hal_timer16.c \
../framework/hal/peripherals/Source/mik32_hal_timer32.c \
../framework/hal/peripherals/Source/mik32_hal_tsens.c \
../framework/hal/peripherals/Source/mik32_hal_usart.c \
../framework/hal/peripherals/Source/mik32_hal_wdt.c 

OBJS += \
./framework/hal/peripherals/Source/mik32_hal.o \
./framework/hal/peripherals/Source/mik32_hal_adc.o \
./framework/hal/peripherals/Source/mik32_hal_crc32.o \
./framework/hal/peripherals/Source/mik32_hal_crypto.o \
./framework/hal/peripherals/Source/mik32_hal_dac.o \
./framework/hal/peripherals/Source/mik32_hal_dma.o \
./framework/hal/peripherals/Source/mik32_hal_eeprom.o \
./framework/hal/peripherals/Source/mik32_hal_gpio.o \
./framework/hal/peripherals/Source/mik32_hal_i2c.o \
./framework/hal/peripherals/Source/mik32_hal_irq.o \
./framework/hal/peripherals/Source/mik32_hal_otp.o \
./framework/hal/peripherals/Source/mik32_hal_pcc.o \
./framework/hal/peripherals/Source/mik32_hal_rtc.o \
./framework/hal/peripherals/Source/mik32_hal_spi.o \
./framework/hal/peripherals/Source/mik32_hal_spifi.o \
./framework/hal/peripherals/Source/mik32_hal_timer16.o \
./framework/hal/peripherals/Source/mik32_hal_timer32.o \
./framework/hal/peripherals/Source/mik32_hal_tsens.o \
./framework/hal/peripherals/Source/mik32_hal_usart.o \
./framework/hal/peripherals/Source/mik32_hal_wdt.o 

C_DEPS += \
./framework/hal/peripherals/Source/mik32_hal.d \
./framework/hal/peripherals/Source/mik32_hal_adc.d \
./framework/hal/peripherals/Source/mik32_hal_crc32.d \
./framework/hal/peripherals/Source/mik32_hal_crypto.d \
./framework/hal/peripherals/Source/mik32_hal_dac.d \
./framework/hal/peripherals/Source/mik32_hal_dma.d \
./framework/hal/peripherals/Source/mik32_hal_eeprom.d \
./framework/hal/peripherals/Source/mik32_hal_gpio.d \
./framework/hal/peripherals/Source/mik32_hal_i2c.d \
./framework/hal/peripherals/Source/mik32_hal_irq.d \
./framework/hal/peripherals/Source/mik32_hal_otp.d \
./framework/hal/peripherals/Source/mik32_hal_pcc.d \
./framework/hal/peripherals/Source/mik32_hal_rtc.d \
./framework/hal/peripherals/Source/mik32_hal_spi.d \
./framework/hal/peripherals/Source/mik32_hal_spifi.d \
./framework/hal/peripherals/Source/mik32_hal_timer16.d \
./framework/hal/peripherals/Source/mik32_hal_timer32.d \
./framework/hal/peripherals/Source/mik32_hal_tsens.d \
./framework/hal/peripherals/Source/mik32_hal_usart.d \
./framework/hal/peripherals/Source/mik32_hal_wdt.d 


# Each subdirectory must supply rules for building sources it contributes
framework/hal/peripherals/Source/%.o: ../framework/hal/peripherals/Source/%.c framework/hal/peripherals/Source/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: GNU RISC-V Cross C Compiler'
	riscv-none-elf-gcc -march=rv32imc -mabi=ilp32 -mcmodel=medlow -msmall-data-limit=8 -mno-save-restore -march=rv32imac_zicsr -Os -fmessage-length=0 -fsigned-char -ffunction-sections -Wall  -g3 -DSET_BK1088 -USET_CLOCK_32K -I"/home/alarm/eclipse-workspace-arm/radioAmur" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/periphery" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/runtime" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/libs" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/core/Include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/peripherals/Include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/utilities/Include" -std=gnu11 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


