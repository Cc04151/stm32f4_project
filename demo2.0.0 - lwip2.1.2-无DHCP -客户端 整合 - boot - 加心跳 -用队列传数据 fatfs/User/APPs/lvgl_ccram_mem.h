#ifndef LVGL_CCRAM_MEM_H
#define LVGL_CCRAM_MEM_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void lvgl_ccram_mem_init(void);
void* lvgl_ccram_malloc(size_t size);
void lvgl_ccram_free(void* ptr);
void* lvgl_ccram_realloc(void* ptr, size_t new_size);

// 内存监控函数
size_t lvgl_ccram_get_used_size(void);
size_t lvgl_ccram_get_free_size(void);
size_t lvgl_ccram_get_total_size(void);

#ifdef __cplusplus
}
#endif

#endif /* LVGL_CCRAM_MEM_H */
