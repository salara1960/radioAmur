################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../framework/shared/libs/dma_lib.c \
../framework/shared/libs/rtc_lib.c \
../framework/shared/libs/spi_lib.c \
../framework/shared/libs/uart_lib.c \
../framework/shared/libs/xprintf.c 

OBJS += \
./framework/shared/libs/dma_lib.o \
./framework/shared/libs/rtc_lib.o \
./framework/shared/libs/spi_lib.o \
./framework/shared/libs/uart_lib.o \
./framework/shared/libs/xprintf.o 

C_DEPS += \
./framework/shared/libs/dma_lib.d \
./framework/shared/libs/rtc_lib.d \
./framework/shared/libs/spi_lib.d \
./framework/shared/libs/uart_lib.d \
./framework/shared/libs/xprintf.d 


# Each subdirectory must supply rules for building sources it contributes
framework/shared/libs/%.o: ../framework/shared/libs/%.c framework/shared/libs/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: GNU RISC-V Cross C Compiler'
	riscv-none-elf-gcc -march=rv32imc -mabi=ilp32 -mcmodel=medlow -msmall-data-limit=8 -mno-save-restore -march=rv32imac_zicsr -Os -fmessage-length=0 -fsigned-char -ffunction-sections -Wall  -g3 -DSET_BK1088 -USET_CLOCK_32K -I"/home/alarm/eclipse-workspace-arm/radioAmur" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/periphery" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/runtime" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/libs" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/core/Include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/peripherals/Include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/utilities/Include" -std=gnu11 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


