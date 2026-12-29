################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/ui/font5x7.c \
../Core/Src/ui/ui_model.c \
../Core/Src/ui/ui_view.c 

OBJS += \
./Core/Src/ui/font5x7.o \
./Core/Src/ui/ui_model.o \
./Core/Src/ui/ui_view.o 

C_DEPS += \
./Core/Src/ui/font5x7.d \
./Core/Src/ui/ui_model.d \
./Core/Src/ui/ui_view.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/ui/%.o Core/Src/ui/%.su Core/Src/ui/%.cyclo: ../Core/Src/ui/%.c Core/Src/ui/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G431xx -c -I../Core/Inc -I../Core/Inc/drivers -I../USB_Device/App -I../USB_Device/Target -I../Drivers/STM32G4xx_HAL_Driver/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32G4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src-2f-ui

clean-Core-2f-Src-2f-ui:
	-$(RM) ./Core/Src/ui/font5x7.cyclo ./Core/Src/ui/font5x7.d ./Core/Src/ui/font5x7.o ./Core/Src/ui/font5x7.su ./Core/Src/ui/ui_model.cyclo ./Core/Src/ui/ui_model.d ./Core/Src/ui/ui_model.o ./Core/Src/ui/ui_model.su ./Core/Src/ui/ui_view.cyclo ./Core/Src/ui/ui_view.d ./Core/Src/ui/ui_view.o ./Core/Src/ui/ui_view.su

.PHONY: clean-Core-2f-Src-2f-ui

