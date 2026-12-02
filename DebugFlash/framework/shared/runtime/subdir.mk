################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
S_UPPER_SRCS += \
../framework/shared/runtime/crt0.S 

OBJS += \
./framework/shared/runtime/crt0.o 

S_UPPER_DEPS += \
./framework/shared/runtime/crt0.d 


# Each subdirectory must supply rules for building sources it contributes
framework/shared/runtime/%.o: ../framework/shared/runtime/%.S framework/shared/runtime/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: GNU RISC-V Cross Assembler'
	riscv-none-elf-gcc -march=rv32imc -mabi=ilp32 -mcmodel=medlow -msmall-data-limit=8 -mno-save-restore -march=rv32imac_zicsr -Os -fmessage-length=0 -fsigned-char -ffunction-sections -Wall  -g3 -x assembler-with-cpp -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -c -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


