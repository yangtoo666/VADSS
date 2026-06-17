################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
C:/STproj/Software_Package/Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.c \
C:/STproj/Software_Package/Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.c 

OBJS += \
./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.o \
./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.o 

C_DEPS += \
./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.d \
./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.d 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.o: C:/STproj/Software_Package/Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.c Middlewares/STM32_MW_CAMERA/sensors/imx335/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m55 -std=gnu11 -DUSE_HAL_DRIVER -DSTM32N647xx -DBSP_UART_RX_DISABLE -DLL_ATON_PLATFORM=LL_ATON_PLAT_STM32N6 -DLL_ATON_OSAL=LL_ATON_OSAL_BARE_METAL -DLL_ATON_SW_FALLBACK -c -I../../../Appli/Core/Inc -I../../../Secure_nsclib -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Device/ST/STM32N6xx/Include -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc/Legacy -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Include -I"C:/STproj/Software_Package/Drivers/BSP/NORFlash" -I"C:/STproj/Software_Package/Drivers/BSP/HyperRAM" -I"C:/STproj/Software_Package/Drivers/BSP/LED" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_ Separation/Drivers/BSP/BUS" -I"C:/STproj/Software_Package/Drivers/BSP/UART" -I"C:/STproj/Software_Package/STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/DSP/Include" -I"C:/STproj/Software_Package/Middlewares/AI/Inc" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/ll_aton" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/Devices/STM32N6XX" -I"C:/STproj/Software_Package/Middlewares/STM32_VISION_MODELS_PP/Inc" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_ Separation/Model" -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -mcmse -MMD -MP -MF"Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"
Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.o: C:/STproj/Software_Package/Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.c Middlewares/STM32_MW_CAMERA/sensors/imx335/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m55 -std=gnu11 -DUSE_HAL_DRIVER -DSTM32N647xx -DBSP_UART_RX_DISABLE -DLL_ATON_PLATFORM=LL_ATON_PLAT_STM32N6 -DLL_ATON_OSAL=LL_ATON_OSAL_BARE_METAL -DLL_ATON_SW_FALLBACK -c -I../../../Appli/Core/Inc -I../../../Secure_nsclib -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Device/ST/STM32N6xx/Include -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/STM32N6xx_HAL_Driver/Inc/Legacy -I../../../../../../STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/Include -I"C:/STproj/Software_Package/Drivers/BSP/NORFlash" -I"C:/STproj/Software_Package/Drivers/BSP/HyperRAM" -I"C:/STproj/Software_Package/Drivers/BSP/LED" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_ Separation/Drivers/BSP/BUS" -I"C:/STproj/Software_Package/Drivers/BSP/UART" -I"C:/STproj/Software_Package/STM32Cube_FW_N6_V1.0.0/Drivers/CMSIS/DSP/Include" -I"C:/STproj/Software_Package/Middlewares/AI/Inc" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/ll_aton" -I"C:/STproj/Software_Package/Middlewares/AI/Npu/Devices/STM32N6XX" -I"C:/STproj/Software_Package/Middlewares/STM32_VISION_MODELS_PP/Inc" -I"C:/STproj/Software_Package/Projects/99_Applications/992_AI_speech_ Separation/Model" -Os -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -mcmse -MMD -MP -MF"Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.d" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Middlewares-2f-STM32_MW_CAMERA-2f-sensors-2f-imx335

clean-Middlewares-2f-STM32_MW_CAMERA-2f-sensors-2f-imx335:
	-$(RM) ./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.cyclo ./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.d ./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.o ./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335.su ./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.cyclo ./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.d ./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.o ./Middlewares/STM32_MW_CAMERA/sensors/imx335/imx335_reg.su

.PHONY: clean-Middlewares-2f-STM32_MW_CAMERA-2f-sensors-2f-imx335

