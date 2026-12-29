################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/drivers/adc_monitor.c \
../Core/Src/drivers/encoder_driver.c \
../Core/Src/drivers/fan_driver.c \
../Core/Src/drivers/st7789.c 

OBJS += \
./Core/Src/drivers/adc_monitor.o \
./Core/Src/drivers/encoder_driver.o \
./Core/Src/drivers/fan_driver.o \
./Core/Src/drivers/st7789.o 

C_DEPS += \
./Core/Src/drivers/adc_monitor.d \
./Core/Src/drivers/encoder_driver.d \
./Core/Src/drivers/fan_driver.d \
./Core/Src/drivers/st7789.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/drivers/%.o Core/Src/drivers/%.su Core/Src/drivers/%.cyclo: ../Core/Src/drivers/%.c Core/Src/drivers/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G431xx -c -I../Core/Inc -I../Core/Inc/drivers -I../USB_Device/App -I../USB_Device/Target -I../Drivers/STM32G4xx_HAL_Driver/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32G4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src-2f-drivers

clean-Core-2f-Src-2f-drivers:
	-$(RM) ./Core/Src/drivers/adc_monitor.cyclo ./Core/Src/drivers/adc_monitor.d ./Core/Src/drivers/adc_monitor.o ./Core/Src/drivers/adc_monitor.su ./Core/Src/drivers/encoder_driver.cyclo ./Core/Src/drivers/encoder_driver.d ./Core/Src/drivers/encoder_driver.o ./Core/Src/drivers/encoder_driver.su ./Core/Src/drivers/fan_driver.cyclo ./Core/Src/drivers/fan_driver.d ./Core/Src/drivers/fan_driver.o ./Core/Src/drivers/fan_driver.su ./Core/Src/drivers/st7789.cyclo ./Core/Src/drivers/st7789.d ./Core/Src/drivers/st7789.o ./Core/Src/drivers/st7789.su

.PHONY: clean-Core-2f-Src-2f-drivers

