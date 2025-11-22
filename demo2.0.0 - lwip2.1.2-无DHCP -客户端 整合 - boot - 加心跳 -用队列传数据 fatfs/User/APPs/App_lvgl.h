#ifndef APP_LVGL_H
#define APP_LVGL_H

#include <stm32f4xx.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "lvgl.h"

void lvgl_timer_task(void * pvParameters);

#endif

