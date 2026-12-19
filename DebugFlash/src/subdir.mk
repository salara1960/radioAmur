################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/air.c \
../src/bk1088.c \
../src/eeprom.c \
../src/enc.c \
../src/fonts.c \
../src/func.c \
../src/main.c \
../src/mpr121.c \
../src/st7789.c 

OBJS += \
./src/air.o \
./src/bk1088.o \
./src/eeprom.o \
./src/enc.o \
./src/fonts.o \
./src/func.o \
./src/main.o \
./src/mpr121.o \
./src/st7789.o 

C_DEPS += \
./src/air.d \
./src/bk1088.d \
./src/eeprom.d \
./src/enc.d \
./src/fonts.d \
./src/func.d \
./src/main.d \
./src/mpr121.d \
./src/st7789.d 


# Each subdirectory must supply rules for building sources it contributes
src/%.o: ../src/%.c src/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: GNU RISC-V Cross C Compiler'
	riscv-none-elf-gcc -march=rv32imc -mabi=ilp32 -mcmodel=medlow -msmall-data-limit=8 -mno-save-restore -march=rv32imac_zicsr -Os -fmessage-length=0 -fsigned-char -ffunction-sections -Wall  -g3 -I"/home/alarm/eclipse-workspace-arm/radioAmur" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/periphery" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/runtime" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/libs" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/core/Include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/peripherals/Include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/utilities/Include" -std=gnu11 -Wl,--print-memory-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


