/*
 * Copyright (c) 2026 Nanjing Xiaoxiongpai Intelligent Technology Co., Ltd.
 * GPIO Homework Implementation
 */

#include <stdio.h>
#include <unistd.h>
#include <stdint.h>

#include "cmsis_os2.h"
#include "ohos_init.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"

// Define GPIO pin IDs
#define LED_GPIO WIFI_IOT_IO_NAME_GPIO_2
#define F1_GPIO WIFI_IOT_IO_NAME_GPIO_11
#define F2_GPIO WIFI_IOT_IO_NAME_GPIO_12

static WifiIotGpioValue g_f1_last_state = WIFI_IOT_GPIO_VALUE1; // Default High (unpressed)
static uint32_t g_f1_last_tick = 0;

static void F1_BothEdgesISR(char *arg) {
  (void)arg;
  uint32_t current_tick = osKernelGetTickCount();
  WifiIotGpioValue val;
  GpioGetInputVal(F1_GPIO, &val);

  if (val == WIFI_IOT_GPIO_VALUE0) {
    if ((g_f1_last_state != WIFI_IOT_GPIO_VALUE0) && (current_tick - g_f1_last_tick >= 15)) {
      GpioSetOutputVal(LED_GPIO, 1);
      printf("[lw418] F1 按下! (下降沿) -> LED ON\n");
      g_f1_last_state = WIFI_IOT_GPIO_VALUE0;
      g_f1_last_tick = current_tick;
    }
    // Always re-register for the opposite edge to prevent permanent lock-up
    GpioRegisterIsrFunc(F1_GPIO, WIFI_IOT_INT_TYPE_EDGE, WIFI_IOT_GPIO_EDGE_RISE_LEVEL_HIGH, F1_BothEdgesISR, NULL);
  } else {
    if ((g_f1_last_state != WIFI_IOT_GPIO_VALUE1) && (current_tick - g_f1_last_tick >= 15)) {
      GpioSetOutputVal(LED_GPIO, 0);
      printf("[lw418] F1 抬起! (上升沿) -> LED OFF\n");
      g_f1_last_state = WIFI_IOT_GPIO_VALUE1;
      g_f1_last_tick = current_tick;
    }
    // Always re-register for the opposite edge to prevent permanent lock-up
    GpioRegisterIsrFunc(F1_GPIO, WIFI_IOT_INT_TYPE_EDGE, WIFI_IOT_GPIO_EDGE_FALL_LEVEL_LOW, F1_BothEdgesISR, NULL);
  }
}

/**
 * Task 1: F2 Edge Trigger -> LED OFF
 */
static void F2_EdgePressed(char *arg)
{
    (void)arg;
    printf("[lw418] F2 按下 -> LED 强行关闭\n");
    GpioSetOutputVal(LED_GPIO, 0);
}

/**
 * Task 3 (Extension): Level Trigger Control
 * Toggles trigger level to avoid flooding.
 */
static void F1_LevelTriggerISR(char *arg) __attribute__((unused));
static void F1_LevelTriggerISR(char *arg) {
  (void)arg;
  WifiIotGpioValue val;
  GpioGetInputVal(F1_GPIO, &val);

  if (val == WIFI_IOT_GPIO_VALUE0) {
    // Low Level (Pressed)
    GpioSetOutputVal(LED_GPIO, 1);
    printf("[DEBUG] Level Low: LED ON\n");
    // Wait for High Level
    GpioRegisterIsrFunc(F1_GPIO, WIFI_IOT_INT_TYPE_LEVEL,
                        WIFI_IOT_GPIO_EDGE_RISE_LEVEL_HIGH, F1_LevelTriggerISR,
                        NULL);
  } else {
    // High Level (Released)
    GpioSetOutputVal(LED_GPIO, 0);
    printf("[DEBUG] Level High: LED OFF\n");
    // Wait for Low Level
    GpioRegisterIsrFunc(F1_GPIO, WIFI_IOT_INT_TYPE_LEVEL,
                        WIFI_IOT_GPIO_EDGE_FALL_LEVEL_LOW, F1_LevelTriggerISR,
                        NULL);
  }
}

static void HomeworkGPIOEntry(void) {
  printf("Initializing GPIO Homework Sample...\n");

  GpioInit();

  // 1. Initialize LED Pin
  IoSetFunc(LED_GPIO, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
  GpioSetDir(LED_GPIO, WIFI_IOT_GPIO_DIR_OUT);
  GpioSetOutputVal(LED_GPIO, 0); // Default OFF

  // 2. Initialize F1 Pin (GPIO 11)
  IoSetFunc(F1_GPIO, WIFI_IOT_IO_FUNC_GPIO_11_GPIO);
  GpioSetDir(F1_GPIO, WIFI_IOT_GPIO_DIR_IN);
  IoSetPull(F1_GPIO, WIFI_IOT_IO_PULL_UP);

  // 3. Initialize F2 Pin (GPIO 12)
  IoSetFunc(F2_GPIO, WIFI_IOT_IO_FUNC_GPIO_12_GPIO);
  GpioSetDir(F2_GPIO, WIFI_IOT_GPIO_DIR_IN);
  IoSetPull(F2_GPIO, WIFI_IOT_IO_PULL_UP);

  /* --- MODE SELECTION --- */

  // F2: Edge Trigger OFF
  GpioRegisterIsrFunc(F2_GPIO, WIFI_IOT_INT_TYPE_EDGE,
                      WIFI_IOT_GPIO_EDGE_FALL_LEVEL_LOW, F2_EdgePressed, NULL);

  // F1: Both Edges ON/OFF & Debug
  GpioRegisterIsrFunc(F1_GPIO, WIFI_IOT_INT_TYPE_EDGE,
                      WIFI_IOT_GPIO_EDGE_FALL_LEVEL_LOW, F1_BothEdgesISR, NULL);

  /* Task 3 (Level Trigger) could be enabled here if needed */
}

APP_FEATURE_INIT(HomeworkGPIOEntry);
