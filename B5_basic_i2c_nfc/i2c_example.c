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
#include <string.h>
#include <unistd.h>

#include "cmsis_os2.h"
#include "nfc.h"
#include "ohos_init.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_i2c.h"
#include "wifiiot_i2c_ex.h"

#define I2C_TASK_STACK_SIZE 1024 * 8
#define I2C_TASK_PRIO 25

#define TEXT "[lw2418]你好，这是 NFC 自定义写入测试！"
#define WEB "liewill.xyz"

static void I2CTask(void) {
  uint8_t ret;
  GpioInit();

  // GPIO_0复用为I2C1_SDA
  IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_IO_FUNC_GPIO_0_I2C1_SDA);

  // GPIO_1复用为I2C1_SCL
  IoSetFunc(WIFI_IOT_IO_NAME_GPIO_1, WIFI_IOT_IO_FUNC_GPIO_1_I2C1_SCL);

  // baudrate: 400kbps
  I2cInit(WIFI_IOT_I2C_IDX_1, 400000);

  I2cSetBaudrate(WIFI_IOT_I2C_IDX_1, 400000);

  printf("[lw2418] I2C NFC 测试开始\n");

  // 写入第一个位置：文本
  ret = storeText(NDEFFirstPos, (uint8_t *)TEXT);
  if (ret != 1) {
    printf("[lw2418] NFC 写入文本失败: %d\n", ret);
  }
  // 写入第二个位置：URI
  ret = storeUrihttp(NDEFLastPos, (uint8_t *)WEB);
  if (ret != 1) {
    printf("[lw2418] NFC 写入 URI 失败: %d\n", ret);
  }
  while (1) {
    printf("=======================================\r\n");
    printf("*********** [lw2418] I2C_NFC 示例 **********\r\n");
    printf("=======================================\r\n");
    printf("请将带有 NFC 功能的手机靠近开发板进行测试！\r\n");
    usleep(2000000); // 延时 2s 打印一次
  }
}

static void I2CExampleEntry(void) {
  osThreadAttr_t attr;

  attr.name = "I2CTask";
  attr.attr_bits = 0U;
  attr.cb_mem = NULL;
  attr.cb_size = 0U;
  attr.stack_mem = NULL;
  attr.stack_size = I2C_TASK_STACK_SIZE;
  attr.priority = I2C_TASK_PRIO;

  if (osThreadNew((osThreadFunc_t)I2CTask, NULL, &attr) == NULL) {
    printf("Falied to create I2CTask!\n");
  }
}

APP_FEATURE_INIT(I2CExampleEntry);