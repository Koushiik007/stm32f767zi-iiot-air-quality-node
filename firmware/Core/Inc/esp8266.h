#ifndef __ESP8266_H
#define __ESP8266_H

#include "stm32f7xx_hal.h"

extern UART_HandleTypeDef huart3;

uint8_t ESP_Init(void);
void ESP_Send(char *str);
uint8_t ESP_WaitFor(char *str, uint32_t timeout);
uint8_t ESP_ConnectWiFi(const char *ssid, const char *password);
uint8_t ESP_SendDataToCloud(const char *apiKey, float temp, uint32_t press, uint8_t hum, uint16_t mq135, uint16_t mq2);

#endif /* __ESP8266_H */
