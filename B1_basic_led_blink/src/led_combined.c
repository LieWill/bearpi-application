/*
 * Copyright (c) 2020 Nanjing Xiaoxiongpai Intelligent Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <unistd.h>

#include "cmsis_os2.h"
#include "ohos_init.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"

typedef enum {
  MODE_FIXED_RATE = 0,
  MODE_FASTER,
  MODE_SLOWER,
  MODE_SIN,
  MODE_COUNT
} LedMode;

static LedMode current_mode = MODE_FIXED_RATE;

static int debouncing = 0;
static int release_mode_counter = 0;

static void ButtonHandler(char *arg) {
  (void)arg;
  static int a = 1;
  if (a == 1)
    a = 0;
  else {
    a = 1;
    return;
  }
  // 防抖处理
  if (debouncing) {
    return;
  }

  debouncing = 1;

  // 读取按键状态
  unsigned int value;
  GpioGetInputVal(WIFI_IOT_IO_NAME_GPIO_11, &value);

  if (value == 0) // 按键按下（低电平）
  {
    // 松手时按顺序切换模式
    switch (release_mode_counter % 4) {
    case 0:
      current_mode = MODE_SIN;
      printf("(lw)切换到正弦频率模式\n");
      break;
    case 1:
      current_mode = MODE_FIXED_RATE;
      printf("(lw)切换到固定频率模式\n");
      break;
    case 2:
      current_mode = MODE_FASTER;
      printf("(lw)切换到频率递增模式\n");
      break;
    case 3:
      current_mode = MODE_SLOWER;
      printf("(lw)切换到频率递减模式\n");
      break;
    default:
      break;
    }

    release_mode_counter++;
  }

  // 延迟500ms，避免按键抖动
  usleep(500000);
  debouncing = 0;
}

static void LedFixedRate(void) {
  GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);
  usleep(500000);
  GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);
  usleep(500000);
}

static void LedFaster(void) {
  for (int delay = 1000000; delay >= 100000; delay -= 100000) {
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);
    usleep(delay / 2);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);
    usleep(delay / 2);
  }
}

static void LedSlower(void) {
  for (int delay = 100000; delay <= 1000000; delay += 100000) {
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);
    usleep(delay / 2);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);
    usleep(delay / 2);
  }
}

static void LedSin(void) {
  static int phase = 0;
  int delay;

  // 使用简单的线性插值模拟正弦波
  if (phase < 25) {
    delay = 50000 + (phase * 16000);
  } else if (phase < 75) {
    delay = 450000 - ((phase - 25) * 16000);
  } else if (phase < 125) {
    delay = 50000 + ((phase - 75) * 16000);
  } else {
    delay = 450000 - ((phase - 125) * 16000);
  }

  GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);
  usleep(delay / 2);
  GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);
  usleep(delay / 2);

  phase = (phase + 1) % 150;
}

static void LedCombinedTask(void) {
  GpioInit();
  IoSetFunc(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
  GpioSetDir(WIFI_IOT_GPIO_IDX_2, WIFI_IOT_GPIO_DIR_OUT);

  // 初始化e1按键（GPIO_11），设置为双边沿触发中断
  IoSetFunc(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_IO_FUNC_GPIO_11_GPIO);
  GpioSetDir(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_GPIO_DIR_IN);
  IoSetPull(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_IO_PULL_UP);

  // 注册按键中断，下降沿触发（按下）
  // 注意：由于API限制，这里只能注册一个中断处理函数
  GpioRegisterIsrFunc(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_INT_TYPE_EDGE,
                      WIFI_IOT_GPIO_EDGE_FALL_LEVEL_LOW, ButtonHandler, NULL);

  unsigned long last_switch_time = 0;
  const unsigned long switch_interval = 3000000; // 3秒切换一次（单位：微秒）

  printf("LED闪烁模式控制程序\n");
  printf("按e1按键切换模式\n");
  printf("当前模式：固定频率模式\n");

  while (1) {
    // 获取当前时间（使用系统启动以来的微秒数）
    unsigned long current_time = osKernelGetTickCount() * 1000; // 转换为微秒

    // 检查是否需要切换模式（每3秒切换一次）
    if (current_time - last_switch_time >= switch_interval) {
      last_switch_time = current_time;
      current_mode = (current_mode + 1) % MODE_COUNT;
      switch (current_mode) {
      case MODE_FIXED_RATE:
        printf("切换到固定频率模式\n");
        break;
      case MODE_FASTER:
        printf("切换到频率递增模式\n");
        break;
      case MODE_SLOWER:
        printf("切换到频率递减模式\n");
        break;
      case MODE_SIN:
        printf("切换到正弦频率模式\n");
        break;
      default:
        break;
      }
    }

    // 执行当前模式的LED闪烁
    switch (current_mode) {
    case MODE_FIXED_RATE:
      LedFixedRate();
      break;
    case MODE_FASTER:
      LedFaster();
      break;
    case MODE_SLOWER:
      LedSlower();
      break;
    case MODE_SIN:
      LedSin();
      break;
    default:
      break;
    }
  }
}

static void LedCombinedEntry(void) {
  osThreadAttr_t attr;

  attr.name = "LedCombinedTask";
  attr.attr_bits = 0U;
  attr.cb_mem = NULL;
  attr.cb_size = 0U;
  attr.stack_mem = NULL;
  attr.stack_size = 512;
  attr.priority = 25;

  if (osThreadNew((osThreadFunc_t)LedCombinedTask, NULL, &attr) == NULL) {
    printf("创建LedCombinedTask失败！\n");
  }
}

APP_FEATURE_INIT(LedCombinedEntry);