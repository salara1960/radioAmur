################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../framework/hal/utilities/ssd1306.c 

OBJS += \
./framework/hal/utilities/ssd1306.o 

C_DEPS += \
./framework/hal/utilities/ssd1306.d 


# Each subdirectory must supply rules for building sources it contributes
framework/hal/utilities/%.o: ../framework/hal/utilities/%.c framework/hal/utilities/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: GNU RISC-V Cross C Compiler'
	riscv-none-elf-gcc -mcmodel=medlow -msmall-data-limit=8 -mno-save-restore -march=rv32imac_zicsr -Os -fmessage-length=0 -fsigned-char -ffunction-sections -Wall  -g3 -I"/home/alarm/Downloads/MIK32/template-c-project" -I"/home/alarm/Downloads/MIK32/template-c-project/framework/shared/include" -I"/home/alarm/Downloads/MIK32/template-c-project/framework/shared/periphery" -I"/home/alarm/Downloads/MIK32/template-c-project/framework/shared/runtime" -I"/home/alarm/Downloads/MIK32/template-c-project/framework/shared/libs" -I"/home/alarm/Downloads/MIK32/template-c-project/framework/hal/core/Include" -I"/home/alarm/Downloads/MIK32/template-c-project/framework/hal/peripherals/Include" -I"/home/alarm/Downloads/MIK32/template-c-project/framework/hal/utilities/Include" -std=gnu11 -march=rv32imac_zicsr -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


