/**
  ******************************************************************************
  * @file           : dht11.c
  * @brief          : Optimized DHT11 Driver with Dynamic Edge Detection
  ******************************************************************************
  */

#include "dht11.h"

/* Microsecond Delay via TIM6 */
static void delay_us(uint16_t us)
{
    __HAL_TIM_SET_COUNTER(&htim6, 0);
    while (__HAL_TIM_GET_COUNTER(&htim6) < us);
}

void DHT11_SetPinOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Pull = GPIO_PULLUP;

    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

void DHT11_SetPinInput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP; // Internal Pull-Up enabled

    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

uint8_t DHT11_ReadByte(void)
{
    uint8_t i = 0;
    uint16_t timeout;

    for (uint8_t j = 0; j < 8; j++)
    {
        // 1. Wait for pin to go HIGH (Start of bit transmission)
        timeout = 0;
        while (!HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
        {
            delay_us(1);
            if (++timeout > 100) return 0; // Timeout error
        }

        // 2. Wait 40 us (Bit '0' pulse width is ~26-28us, Bit '1' is ~70us)
        delay_us(40);

        // 3. Sample line
        if (!HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
        {
            i &= ~(1 << (7 - j)); // Bit is '0'
        }
        else
        {
            i |= (1 << (7 - j));  // Bit is '1'

            // Wait for remaining HIGH pulse to finish
            timeout = 0;
            while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
            {
                delay_us(1);
                if (++timeout > 100) return 0; // Timeout error
            }
        }
    }

    return i;
}

uint8_t DHT11_Read(DHT11_DataTypedef *data)
{
    uint8_t Rh1 = 0, Rh2 = 0, T1 = 0, T2 = 0, Check = 0;
    uint16_t timeout = 0;

    // --- STEP 1: Send Start Signal ---
    DHT11_SetPinOutput();
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET);
    HAL_Delay(18); // Pull LOW for at least 18 ms

    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
    delay_us(20);  // Pull HIGH for 20 us

    DHT11_SetPinInput(); // Switch to Input with PULLUP

    // --- STEP 2: Wait for DHT11 Response (LOW for ~80 us) ---
    timeout = 0;
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
    {
        delay_us(1);
        if (++timeout > 100) return 0; // Sensor didn't respond (Line stayed HIGH)
    }

    // --- STEP 3: Wait for DHT11 Response HIGH (~80 us) ---
    timeout = 0;
    while (!HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
    {
        delay_us(1);
        if (++timeout > 100) return 0; // Line stuck LOW
    }

    // --- STEP 4: Wait for LOW (End of response, start of data transmission) ---
    timeout = 0;
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
    {
        delay_us(1);
        if (++timeout > 100) return 0; // Line stuck HIGH
    }

    // --- STEP 5: Read 40 Data Bits (5 Bytes) ---
    Rh1   = DHT11_ReadByte();
    Rh2   = DHT11_ReadByte();
    T1    = DHT11_ReadByte();
    T2    = DHT11_ReadByte();
    Check = DHT11_ReadByte();

    // --- STEP 6: Verify Checksum ---
    if (Check == (uint8_t)(Rh1 + Rh2 + T1 + T2))
    {
        data->Humidity    = Rh1;
        data->Temperature = T1;
        return 1; // Success!
    }

    return 0; // Checksum Mismatch Error
}
