#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f7xx_hal.h"

extern TIM_HandleTypeDef htim6;

#define DHT11_PORT GPIOE
#define DHT11_PIN  GPIO_PIN_0

typedef struct
{
    uint8_t Temperature;
    uint8_t Humidity;
} DHT11_DataTypedef;

void DHT11_SetPinOutput(void);
void DHT11_SetPinInput(void);
void DHT11_Start(void);
uint8_t DHT11_CheckResponse(void);
uint8_t DHT11_ReadByte(void);
uint8_t DHT11_Read(DHT11_DataTypedef *data);

#endif /* __DHT11_H */
