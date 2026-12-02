################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../framework/hal/core/Source/mik32_hal_scr1_timer.c 

OBJS += \
./framework/hal/core/Source/mik32_hal_scr1_timer.o 

C_DEPS += \
./framework/hal/core/Source/mik32_hal_scr1_timer.d 


# Each subdirectory must supply rules for building sources it contributes
framework/hal/core/Source/%.o: ../framework/hal/core/Source/%.c framework/hal/core/Source/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: GNU RISC-V Cross C Compiler'
	riscv-none-elf-gcc -march=rv32imc -mabi=ilp32 -mcmodel=medlow -msmall-data-limit=8 -mno-save-restore -march=rv32imac_zicsr -Os -fmessage-length=0 -fsigned-char -ffunction-sections -Wall  -g3 -DSET_BK1088 -USET_CLOCK_32K -I"/home/alarm/eclipse-workspace-arm/radioAmur" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/periphery" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/runtime" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/shared/libs" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/core/Include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/peripherals/Include" -I"/home/alarm/eclipse-workspace-arm/radioAmur/framework/hal/utilities/Include" -std=gnu11 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


