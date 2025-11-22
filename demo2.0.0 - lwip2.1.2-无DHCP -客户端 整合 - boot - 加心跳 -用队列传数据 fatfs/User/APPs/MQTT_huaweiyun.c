#include <MQTT_huaweiyun.h>


#define NOTIFY_IDLE_ISR_BIT     (1ul<<0ul)
#define NOTIFY_SENSOR_DATA_BIT  (1ul<<1ul)


void process_idle_data_isr(void);
void process_sensor_data(void);
void setup_custom_allocator(void);
void json_pack(Environmental_data_DOUBLE* env_Data);
int parse_json_with_cjson(const char* json_str);

int parse_mqtt_json(const char* mqtt_message) ;
void MQTT(void)
{
	uint32_t ulNotifiedValue;
	setup_custom_allocator();
	vTaskDelay(10000);
	g_TakeSem_MQTThandle();//阻塞知道MQTT连接成功
	MQTT_PRINT("MQTT success");
	while(1)
	{
		xTaskNotifyWait(0x00,0x03, &ulNotifiedValue, portMAX_DELAY);
		MQTT_PRINT("Value :%x",ulNotifiedValue);
		if((ulNotifiedValue&NOTIFY_IDLE_ISR_BIT) != 0)  //MQTT接收到云端下发指令
		{
			process_idle_data_isr();
		}
		
		if((ulNotifiedValue&NOTIFY_SENSOR_DATA_BIT) != 0)  //MQTT发送环境数据指令
		{
			process_sensor_data();
		}
	}
}

void build_escaped_service_json(char* buffer, size_t buffer_size, 
                               const char* service_id, float temperature) {
    snprintf(buffer, buffer_size,
        "{\\\"services\\\": ["
            "{\\\"service_id\\\": \\\"%s\\\"\\,"
            "\\\"properties\\\": {"
                "\\\"temperature\\\": %.2f"
            "}"
            "}"
        "]}",
        service_id, temperature);
}

void process_sensor_data(void)
{
	char json_buffer[256];
	Environmental_data_DOUBLE ENV_MQTT;
	MQTT_ReceiveSensorData(&ENV_MQTT,1000);
	MQTT_PRINT("Temp: %.1f humidity :%.1f",ENV_MQTT.temp,ENV_MQTT.humidity);
	
	build_escaped_service_json(json_buffer, sizeof(json_buffer),SERVICE_ID,ENV_MQTT.temp);
	printf("%s\n",json_buffer);									 //通过串口打印json出来
	printf("%d\n",strlen(json_buffer));
	
	if(ESP8266_MQTTPUB(User_ESP8266_MQTT_PUBTOPIC,json_buffer) == ESP8266_OK){
		DBGESP8266_PRINT("MQTT PUB\r\n");
	}
}

void process_idle_data_isr(void)
{
	char* raw_message = clear_idle();
	if(raw_message != NULL) {
			printf("[MQTT TASK] Processing: %s\n", raw_message);
			parse_json_with_cjson(raw_message);
			vPortFree(raw_message);  // 使用FreeRTOS的free
	}
}

//初始化Cjson内存分配
void setup_custom_allocator(void) {
    cJSON_Hooks hooks;
    hooks.malloc_fn = pvPortMalloc;
    hooks.free_fn = vPortFree;
    
    cJSON_InitHooks(&hooks);
}

// 通过查找花括号提取JSON
char* extract_json_by_brace(const char* mqtt_message) {
    printf("原始消息: %s\n", mqtt_message);
    
    // 查找JSON开始的 '{'
    const char* brace_start = strchr(mqtt_message, '{');
    if (brace_start == NULL) {
        printf("错误: 没有找到JSON开始标记 '{'\n");
        return NULL;
    }
    
    // 查找JSON结束的 '}'
    const char* brace_end = strrchr(mqtt_message, '}');
    if (brace_end == NULL) {
        printf("错误: 没有找到JSON结束标记 '}'\n");
        return NULL;
    }
    
    // 计算JSON长度
    int json_length = brace_end - brace_start + 1;
    printf("JSON长度: %d\n", json_length);
    
		// 检查剩余内存
		size_t free_heap = xPortGetFreeHeapSize();
		printf("剩余堆内存: %d bytes\n", free_heap);

		if (free_heap < json_length + 1) {
				printf("错误: 内存不足，需要 %d，剩余 %d\n", json_length + 1, free_heap);
			        // 详细内存诊断
        printf("内存诊断:\n");
        printf(" - 当前剩余: %d\n", xPortGetFreeHeapSize());
        printf(" - 历史最小: %d\n", xPortGetMinimumEverFreeHeapSize());
				return NULL;
		}
		
    // 分配内存并复制JSON数据
    char* json_str = (char*)pvPortMalloc(json_length + 1);
    if (json_str == NULL) {
        printf("错误: 内存分配失败\n");
        return NULL;
    }
    
    strncpy(json_str, brace_start, json_length);
    json_str[json_length] = '\0';
    printf("提取的JSON: %s\n", json_str);
    
    return json_str;
}

// 解析JSON数据
int parse_mqtt_json(const char* mqtt_message) {
    printf("\n=== Starting JSON Parse ===\n");
    
    // 1. 提取JSON部分
    char* json_str = extract_json_by_brace(mqtt_message);
    if (json_str == NULL) {
        return -1;
    }
    
    // 2. 解析JSON
    cJSON* root = cJSON_Parse(json_str);
    if (root == NULL) {
        const char* error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            printf("Error: JSON parse error before: %s\n", error_ptr);
        }
        free(json_str);
        return -2;
    }
    printf("JSON parse success\n");
    
    // 3. 提取key字段
    cJSON* key_item = cJSON_GetObjectItemCaseSensitive(root, "LED");
    if (cJSON_IsString(key_item) && (key_item->valuestring != NULL)) {
        printf("Parsed key value: %s\n", key_item->valuestring);
        
        // 根据key值执行操作
        if (strcmp(key_item->valuestring, "on") == 0) {
            printf("ACTION: Turn device ON\n");
            // 执行打开操作
        }
        else if (strcmp(key_item->valuestring, "off") == 0) {
            printf("ACTION: Turn device OFF\n");
            // 执行关闭操作
        }
        else {
            printf("ACTION: Unknown command - %s\n", key_item->valuestring);
        }
    } else {
        printf("Error: 'key' field not found or not a string\n");
    }
    
    // 4. 打印完整的JSON结构（调试用）
    char* printed_json = cJSON_Print(root);
    if (printed_json != NULL) {
        printf("Formatted JSON: %s\n", printed_json);
        free(printed_json);
    }
    
    // 5. 清理内存
    cJSON_Delete(root);
    free(json_str);
    
    printf("=== JSON Parse Complete ===\n\n");
    return 0;
}

// 使用cJSON API解析JSON数据
int parse_json_with_cjson(const char* mqtt_message) {
	    // 1. 提取JSON部分
    char* json_str = extract_json_by_brace(mqtt_message);
    if (json_str == NULL) {
        return -1;
    }
    printf("\n=== 开始cJSON解析 ===\n");
    
    // 1. 解析JSON字符串
    cJSON* root = cJSON_Parse(json_str);
    if (root == NULL) {
        const char* error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            printf("cJSON解析错误: %s\n", error_ptr);
        }
        return -1;
    }
    printf("? cJSON解析成功\n");
    
    // 2. 检查是否是对象类型
    if (!cJSON_IsObject(root)) {
        printf("错误: JSON根节点不是对象\n");
        cJSON_Delete(root);
        return -2;
    }
    printf("? JSON根节点是对象类型\n");
    
    // 3. 获取key字段
    cJSON* key_item = cJSON_GetObjectItem(root, "LED");
    if (key_item == NULL) {
        printf("错误: 未找到'key'字段\n");
        cJSON_Delete(root);
        return -3;
    }
    
    // 4. 检查key字段类型
    if (!cJSON_IsString(key_item)) {
        printf("错误: 'key'字段不是字符串类型\n");
        cJSON_Delete(root);
        return -4;
    }
    
    // 5. 获取key的值
    const char* key_value = key_item->valuestring;
    printf("? 解析到key字段值: %s\n", key_value);
    
    // 6. 根据key值执行相应操作
    if (strcmp(key_value, "on") == 0) {
        printf("执行操作: 打开设备\n");
        // 这里添加打开设备的代码
    }
    else if (strcmp(key_value, "off") == 0) {
        printf("执行操作: 关闭设备\n");
        // 这里添加关闭设备的代码
    }
    else if (strcmp(key_value, "reset") == 0) {
        printf("执行操作: 重置设备\n");
        // 这里添加重置设备的代码
    }
    else {
        printf("未知操作: %s\n", key_value);
    }
    
    // 7. 打印格式化JSON（调试用）
    char* formatted_json = cJSON_Print(root);
    if (formatted_json != NULL) {
        printf("?? 格式化JSON:\n%s\n", formatted_json);
        free(formatted_json);
    }
    
    // 8. 遍历所有字段（通用方法）
    printf("\n?? 遍历所有字段:\n");
    cJSON* current_item = NULL;
    cJSON_ArrayForEach(current_item, root) {
        if (cJSON_IsString(current_item)) {
            printf("  字段: %s = %s\n", current_item->string, current_item->valuestring);
        }
        else if (cJSON_IsNumber(current_item)) {
            printf("  字段: %s = %d\n", current_item->string, current_item->valueint);
        }
        else if (cJSON_IsBool(current_item)) {
            printf("  字段: %s = %s\n", current_item->string, cJSON_IsTrue(current_item) ? "true" : "false");
        }
    }
    
    // 9. 清理内存
    cJSON_Delete(root);
    printf("? cJSON内存清理完成\n");
    printf("=== cJSON解析结束 ===\n\n");
    
    return 0;
}
