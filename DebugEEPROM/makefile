################################################################################
# Automatically-generated file. Do not edit!
################################################################################

-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include src/subdir.mk
-include framework/shared/runtime/subdir.mk
-include framework/shared/libs/subdir.mk
-include framework/hal/peripherals/Source/subdir.mk
-include framework/hal/core/Source/subdir.mk
-include DebugEEPROM/src/subdir.mk
-include DebugEEPROM/framework/shared/runtime/subdir.mk
-include DebugEEPROM/framework/shared/libs/subdir.mk
-include subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(ASM_DEPS)),)
-include $(ASM_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

OPTIONAL_TOOL_DEPS := \
$(wildcard ../makefile.defs) \
$(wildcard ../makefile.init) \
$(wildcard ../makefile.targets) \


BUILD_ARTIFACT_NAME := template-c-project
BUILD_ARTIFACT_EXTENSION := elf
BUILD_ARTIFACT_PREFIX :=
BUILD_ARTIFACT := $(BUILD_ARTIFACT_PREFIX)$(BUILD_ARTIFACT_NAME)$(if $(BUILD_ARTIFACT_EXTENSION),.$(BUILD_ARTIFACT_EXTENSION),)

# Add inputs and outputs from these tool invocations to the build variables 
SECONDARY_FLASH += \
template-c-project.hex \


# All Target
all:
	+@$(MAKE) --no-print-directory main-build && $(MAKE) --no-print-directory post-build

# Main-build Target
main-build: template-c-project.elf secondary-outputs

# Tool invocations
template-c-project.elf: $(OBJS) $(USER_OBJS) makefile objects.mk $(OPTIONAL_TOOL_DEPS)
	@echo 'Building target: $@'
	@echo 'Invoking: GNU RISC-V Cross C Linker'
	riscv-none-elf-gcc -mcmodel=medlow -msmall-data-limit=8 -mno-save-restore -march=rv32imac_zicsr -Os -fmessage-length=0 -fsigned-char -ffunction-sections -Wall  -g3 -T "/home/alarm/Downloads/MIK32/template-c-project/framework/shared/ldscripts/spifi.ld" -nostartfiles -Xlinker --gc-sections -L"/home/alarm/Downloads/MIK32/template-c-project/framework/shared/ldscripts" -Wl,-Map,"template-c-project.map" --specs=nano.specs -v -o "template-c-project.elf" $(OBJS) $(USER_OBJS) $(LIBS)
	@echo 'Finished building target: $@'
	@echo ' '

template-c-project.hex: template-c-project.elf makefile objects.mk $(OPTIONAL_TOOL_DEPS)
	@echo 'Invoking: GNU RISC-V Cross Create Flash Image'
	riscv-none-elf-objcopy -O ihex "template-c-project.elf"  "template-c-project.hex"
	@echo 'Finished building: $@'
	@echo ' '

# Other Targets
clean:
	-$(RM) $(OBJS)$(SECONDARY_FLASH)$(ASM_DEPS)$(S_UPPER_DEPS)$(C_DEPS) template-c-project.elf
	-@echo ' '

post-build:
	-riscv-none-elf-objcopy -O binary "template-c-project.elf" "template-c-project.bin" && ls -la | grep "template-c-project.*"
	-@echo ' '

secondary-outputs: $(SECONDARY_FLASH)

.PHONY: all clean dependents main-build post-build

-include ../makefile.targets
