################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Application/User/Core/main.c \
C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/Appli/Core/Src/stm32n6xx_hal_msp.c \
C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/Appli/Core/Src/stm32n6xx_it.c \
../Application/User/Core/syscalls.c \
../Application/User/Core/sysmem.c 

OBJS += \
./Application/User/Core/main.o \
./Application/User/Core/stm32n6xx_hal_msp.o \
./Application/User/Core/stm32n6xx_it.o \
./Application/User/Core/syscalls.o \
./Application/User/Core/sysmem.o 

C_DEPS += \
./Application/User/Core/main.d \
./Application/User/Core/stm32n6xx_hal_msp.d \
./Application/User/Core/stm32n6xx_it.d \
./Application/User/Core/syscalls.d \
./Application/User/Core/sysmem.d 


# Each subdirectory must supply rules for building sources it contributes
Application/User/Core/%.o Application/User/Core/%.su Application/User/Core/%.cyclo: ../Application/User/Core/%.c Application/User/Core/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m55 -std=gnu11 -DUSE_HAL_DRIVER -DSTM32N647xx -DBSP_UART_RX_DISABLE -DLL_ATON_PLATFORM=LL_ATON_PLAT_STM32N6 -DLL_ATON_OSAL=LL_ATON_OSAL_BARE_METAL -c -I../../../Appli/Core/Inc -I"C:/STproj/Software_Package/STM32Cube_FW_N6_V1.0.0/Middlewares/ST/STM32_ExtMem_Manager" -I../../../Secure_nsclib -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Device/ST/STM32N6xx/Include -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc/Legacy -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Include -I"C:/STproj/Software_Package/Drivers/BSP/NORFlash" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/STM32CubeIDE/Appli/Drivers/BSP/ES8388" -I"C:/STproj/Software_Package/Drivers/BSP/HyperRAM" -I"C:/STproj/Software_Package/Drivers/BSP/LED" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/Drivers/BSP/BUS" -I"C:/STproj/Software_Package/Drivers/BSP/UART" -I"C:/STproj/Software_Package/STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/DSP/Include" -I"C:/STproj/Software_Package/Middlewares/AI/Inc" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/ll_aton" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/Devices/STM32N6XX" -I"C:/STproj/Software_Package/Middlewares/STM32_VISION_MODELS_PP/Inc" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/STM32CubeIDE/Appli/Drivers" -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -mcmse -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"
Application/User/Core/stm32n6xx_hal_msp.o: C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/Appli/Core/Src/stm32n6xx_hal_msp.c Application/User/Core/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m55 -std=gnu11 -DUSE_HAL_DRIVER -DSTM32N647xx -DBSP_UART_RX_DISABLE -DLL_ATON_PLATFORM=LL_ATON_PLAT_STM32N6 -DLL_ATON_OSAL=LL_ATON_OSAL_BARE_METAL -c -I../../../Appli/Core/Inc -I"C:/STproj/Software_Package/STM32Cube_FW_N6_V1.0.0/Middlewares/ST/STM32_ExtMem_Manager" -I../../../Secure_nsclib -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Device/ST/STM32N6xx/Include -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc/Legacy -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Include -I"C:/STproj/Software_Package/Drivers/BSP/NORFlash" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/STM32CubeIDE/Appli/Drivers/BSP/ES8388" -I"C:/STproj/Software_Package/Drivers/BSP/HyperRAM" -I"C:/STproj/Software_Package/Drivers/BSP/LED" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/Drivers/BSP/BUS" -I"C:/STproj/Software_Package/Drivers/BSP/UART" -I"C:/STproj/Software_Package/STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/DSP/Include" -I"C:/STproj/Software_Package/Middlewares/AI/Inc" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/ll_aton" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/Devices/STM32N6XX" -I"C:/STproj/Software_Package/Middlewares/STM32_VISION_MODELS_PP/Inc" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/STM32CubeIDE/Appli/Drivers" -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -mcmse -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"
Application/User/Core/stm32n6xx_it.o: C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/Appli/Core/Src/stm32n6xx_it.c Application/User/Core/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m55 -std=gnu11 -DUSE_HAL_DRIVER -DSTM32N647xx -DBSP_UART_RX_DISABLE -DLL_ATON_PLATFORM=LL_ATON_PLAT_STM32N6 -DLL_ATON_OSAL=LL_ATON_OSAL_BARE_METAL -c -I../../../Appli/Core/Inc -I"C:/STproj/Software_Package/STM32Cube_FW_N6_V1.0.0/Middlewares/ST/STM32_ExtMem_Manager" -I../../../Secure_nsclib -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Device/ST/STM32N6xx/Include -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc/Legacy -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Include -I"C:/STproj/Software_Package/Drivers/BSP/NORFlash" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/STM32CubeIDE/Appli/Drivers/BSP/ES8388" -I"C:/STproj/Software_Package/Drivers/BSP/HyperRAM" -I"C:/STproj/Software_Package/Drivers/BSP/LED" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/Drivers/BSP/BUS" -I"C:/STproj/Software_Package/Drivers/BSP/UART" -I"C:/STproj/Software_Package/STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/DSP/Include" -I"C:/STproj/Software_Package/Middlewares/AI/Inc" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/ll_aton" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/Devices/STM32N6XX" -I"C:/STproj/Software_Package/Middlewares/STM32_VISION_MODELS_PP/Inc" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_Separation/STM32CubeIDE/Appli/Drivers" -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -mcmse -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Application-2f-User-2f-Core

clean-Application-2f-User-2f-Core:
	-$(RM) ./Application/User/Core/main.cyclo ./Application/User/Core/main.d ./Application/User/Core/main.o ./Application/User/Core/main.su ./Application/User/Core/stm32n6xx_hal_msp.cyclo ./Application/User/Core/stm32n6xx_hal_msp.d ./Application/User/Core/stm32n6xx_hal_msp.o ./Application/User/Core/stm32n6xx_hal_msp.su ./Application/User/Core/stm32n6xx_it.cyclo ./Application/User/Core/stm32n6xx_it.d ./Application/User/Core/stm32n6xx_it.o ./Application/User/Core/stm32n6xx_it.su ./Application/User/Core/syscalls.cyclo ./Application/User/Core/syscalls.d ./Application/User/Core/syscalls.o ./Application/User/Core/syscalls.su ./Application/User/Core/sysmem.cyclo ./Application/User/Core/sysmem.d ./Application/User/Core/sysmem.o ./Application/User/Core/sysmem.su

.PHONY: clean-Application-2f-User-2f-Core

