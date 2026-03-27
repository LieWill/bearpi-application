/*
 * PWM 作业 - 小熊派 BearPi-HM Nano
 * (1) 对应 GPIO 口输出恒定的 PWM，然后输出一段时间后取消，实现 LED 闪烁效果。
 * (2) 对应 GPIO 口输出数值不断变大的
 * PWM，到达极值后再重回初始状态，实现呼吸灯的效果。
 */

#include "cmsis_os2.h"
#include "ohos_init.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_pwm.h"
#include <stdio.h>
#include <unistd.h>

#define LED_GPIO WIFI_IOT_IO_NAME_GPIO_2
#define LED_PWM_PORT WIFI_IOT_PWM_PORT_PWM2
#define PWM_FREQ 40000
#define PWM_TASK_STACK_SIZE 1024
#define PWM_TASK_PRIO 25

/**
 * PWM 作业任务函数
 */
static void PWMHomeworkTask(void) {
  // 初始化 GPIO 和 PWM
  GpioInit();
  // 设置 GPIO_2 引脚复用功能为 PWM2 输出
  IoSetFunc(LED_GPIO, WIFI_IOT_IO_FUNC_GPIO_2_PWM2_OUT);
  // 初始化 PWM 2 模块
  PwmInit(LED_PWM_PORT);

  while (1) {
    // --- 任务 (1): 恒定 PWM 闪烁 ---
    printf("[lw2418] --- 任务 (1) 开始: 恒定 PWM 闪烁实验 ---\n");
    for (int i = 0; i < 5; i++) {
      // 调用 PwmStart 输出 50% 占空比的 PWM (20000/40000)
      PwmStart(LED_PWM_PORT, PWM_FREQ / 2, PWM_FREQ);
      printf("[lw2418] LED 开启 (PWM 50%% 占空比) - 循环次数: %d\n", i + 1);
      usleep(500000); // 持续 500ms

      // 调用 PwmStop 取消输出
      PwmStop(LED_PWM_PORT);
      printf("[lw2418] LED 关闭 (PWM 停止输出)\n");
      usleep(500000); // 持续 500ms
    }

    // --- 任务 (2): 呼吸灯效果 (数值不断变大 -> 重回初态) ---``
    printf("[lw2418] --- 任务 (2) 开始: 呼吸灯效果 (锯齿波) ---\n");
    int repeat_cycles = 5; // 重复 5 个周期
    for (int c = 0; c < repeat_cycles; c++) {
      printf("[lw2418] 正在执行呼吸灯周期: %d/%d\n", c + 1, repeat_cycles);
      for (unsigned short duty = 0; duty < PWM_FREQ; duty += 200) {
        // PWM 占空比不断变大
        PwmStart(LED_PWM_PORT, duty, PWM_FREQ);
        usleep(5000); // 5ms 步进时长
      }
      // 到达极值后重回初始状态
      PwmStop(LED_PWM_PORT);
      usleep(200000); // 短暂停顿，增强视觉重置感
    }

    printf("[lw2418] 本次作业演示完毕，2秒后重启循环...\r\n");
    sleep(2);
  }
}

/**
 * PWM 作业启动入口
 */
static void PWMHomeworkEntry(void) {
  osThreadAttr_t attr;

  attr.name = "PWMHomeworkTask";
  attr.attr_bits = 0U;
  attr.cb_mem = NULL;
  attr.cb_size = 0U;
  attr.stack_mem = NULL;
  attr.stack_size = 1024;
  attr.priority = 25;

  // 创建线程
  if (osThreadNew((osThreadFunc_t)PWMHomeworkTask, NULL, &attr) == NULL) {
    printf("[lw2418] 创建 PWMHomeworkTask 失败!\n");
  }
}

// 注册应用启动
APP_FEATURE_INIT(PWMHomeworkEntry);
