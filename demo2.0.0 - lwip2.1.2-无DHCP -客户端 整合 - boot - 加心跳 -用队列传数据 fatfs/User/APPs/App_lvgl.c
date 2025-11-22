#include <App_lvgl.h>

SemaphoreHandle_t     xMutex;

void lvgl_timer_task(void * pvParameters)
{
		RCC->AHB1ENR |= RCC_AHB1ENR_CCMDATARAMEN;
    xMutex = xSemaphoreCreateMutex();
    lv_obj_t * btn2 = lv_btn_create(lv_scr_act());
    lv_obj_set_size(btn2,100,100);
    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(btn2, LV_OBJ_FLAG_CHECKABLE);
    lv_obj_t * label2 = lv_label_create(btn2);
    lv_label_set_text(label2, "Toggle");
    lv_obj_center(label2);
    while(1)
    {
        if(pdTRUE == xSemaphoreTake(xMutex,portMAX_DELAY))    
        {
            lv_timer_handler();        
            xSemaphoreGive(xMutex);
        }
        vTaskDelay(pdMS_TO_TICKS(1));            
    }
}


