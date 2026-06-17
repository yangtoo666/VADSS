################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
S_SRCS += \
../Application/User/Startup/startup_stm32n647x0hxq_fsbl.s 

OBJS += \
./Application/User/Startup/startup_stm32n647x0hxq_fsbl.o 

S_DEPS += \
./Application/User/Startup/startup_stm32n647x0hxq_fsbl.d 


# Each subdirectory must supply rules for building sources it contributes
Application/User/Startup/%.o: ../Application/User/Startup/%.s Application/User/Startup/subdir.mk
	arm-none-eabi-gcc -mcpu=cortex-m55 -g3 -DDEBUG -c -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/STM32CubeIDE/FSBL/Drivers/BSP/Inc" -x assembler-with-cpp -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@" "$<"

clean: clean-Application-2f-User-2f-Startup

clean-Application-2f-User-2f-Startup:
	-$(RM) ./Application/User/Startup/startup_stm32n647x0hxq_fsbl.d ./Application/User/Startup/startup_stm32n647x0hxq_fsbl.o

.PHONY: clean-Application-2f-User-2f-Startup

