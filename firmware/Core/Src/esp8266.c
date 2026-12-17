/**
  ******************************************************************************
  * @file           : esp8266.c
  * @brief          : ESP8266 WiFi & ThingSpeak Driver for STM32
  ******************************************************************************
  */

#include "esp8266.h"
#include <string.h>
#include <stdio.h>

char rxBuffer[300];

void ESP_Send(char *str)
{
    // Clear UART error flags & flush register
    __HAL_UART_CLEAR_OREFLAG(&huart3);
    __HAL_UART_CLEAR_NEFLAG(&huart3);
    __HAL_UART_CLEAR_FEFLAG(&huart3);
    __HAL_UART_FLUSH_DRREGISTER(&huart3);

    HAL_UART_Transmit(&huart3, (uint8_t*)str, strlen(str), 1000);
}

uint8_t ESP_WaitFor(char *str, uint32_t timeout)
{
    uint32_t start_time = HAL_GetTick();
    uint16_t idx = 0;

    memset(rxBuffer, 0, sizeof(rxBuffer));

    while ((HAL_GetTick() - start_time) < timeout)
    {
        uint8_t ch = 0;

        if (HAL_UART_Receive(&huart3, &ch, 1, 10) == HAL_OK)
        {
            if (idx < sizeof(rxBuffer) - 1)
            {
                rxBuffer[idx++] = ch;
                rxBuffer[idx] = '\0';

                if (strstr(rxBuffer, str) != NULL)
                {
                    return 1; // Found target response!
                }
            }
        }
    }

    return 0; // Timeout
}

/**
 * @brief Initialize & Test ESP-01 with 5 retries
 */
uint8_t ESP_Init(void)
{
    for (uint8_t i = 0; i < 5; i++)
    {
        ESP_Send("AT\r\n");
        if (ESP_WaitFor("OK", 1000))
        {
            return 1; // ESP8266 responded successfully!
        }
        HAL_Delay(500);
    }
    return 0; // Failed after 5 retries
}

/**
 * @brief Smart WiFi Connection Routine (Auto-detects existing connection)
 */
uint8_t ESP_ConnectWiFi(const char *ssid, const char *password)
{
    char cmd[128];

    // 1. Check if ESP-01 is ALREADY connected to WiFi
    ESP_Send("AT+CWJAP?\r\n");
    if (ESP_WaitFor("No AP", 1000) == 0)
    {
        // If response does NOT say "No AP", we are ALREADY connected!
        return 1;
    }

    // 2. Set Station Mode
    ESP_Send("AT+CWMODE=1\r\n");
    ESP_WaitFor("OK", 1000);

    // 3. Connect to Access Point
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, password);
    ESP_Send(cmd);

    // 4. Check for any success signal (GOT IP, CONNECTED, ALREADY, or OK)
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < 10000)
    {
        if (ESP_WaitFor("GOT IP", 500) ||
            ESP_WaitFor("OK", 500) ||
            ESP_WaitFor("CONNECTED", 500) ||
            ESP_WaitFor("ALREADY", 500))
        {
            return 1; // Connected!
        }
    }

    return 0; // Failed
}

/**
 * @brief Upload 5 sensor readings to ThingSpeak Cloud
 */
uint8_t ESP_SendDataToCloud(const char *apiKey, float temp, uint32_t press, uint8_t hum, uint16_t mq135, uint16_t mq2)
{
    char cmd[256];
    char getReq[256];

    // 1. Establish TCP Connection to ThingSpeak
    ESP_Send("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80\r\n");
    if (!ESP_WaitFor("CONNECT", 4000) && !ESP_WaitFor("OK", 2000))
        return 0;

    // 2. Format HTTP GET URL with Sensor Parameters
    sprintf(getReq, "GET /update?api_key=%s&field1=%.1f&field2=%ld&field3=%d&field4=%d&field5=%d\r\n",
            apiKey, temp, (long)press, hum, mq135, mq2);

    // 3. Send Payload Length
    sprintf(cmd, "AT+CIPSEND=%d\r\n", (int)strlen(getReq));
    ESP_Send(cmd);

    if (ESP_WaitFor(">", 2000))
    {
        // 4. Send HTTP Request
        ESP_Send(getReq);
        return ESP_WaitFor("SEND OK", 3000);
    }

    return 0;
}
