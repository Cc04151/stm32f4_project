#include "lvgl.h"
#include <string.h>

// 在CCRAM中定义LVGL内存池
__attribute__((section(".ccmram"))) 
static uint8_t lvgl_heap[32 * 1024];  // 32KB在CCRAM中

// 内存块结构
typedef struct mem_block {
    size_t size;
    uint8_t used;
    struct mem_block* next;
} mem_block_t;

static mem_block_t* heap_start = NULL;

// 初始化内存管理器
void lvgl_ccram_mem_init(void) {
    heap_start = (mem_block_t*)lvgl_heap;
    heap_start->size = sizeof(lvgl_heap) - sizeof(mem_block_t);
    heap_start->used = 0;
    heap_start->next = NULL;
    
}

// 内存分配
void* lvgl_ccram_malloc(size_t size) {
    if (heap_start == NULL) {
        lvgl_ccram_mem_init();
    }
    
    if (size == 0) return NULL;
    
    // 内存对齐
    size = (size + 3) & ~3;
    
    mem_block_t* current = heap_start;
    mem_block_t* best_fit = NULL;
    
    // 首次适应算法
    while (current != NULL) {
        if (!current->used && current->size >= size) {
            if (best_fit == NULL || current->size < best_fit->size) {
                best_fit = current;
            }
        }
        current = current->next;
    }
    
    if (best_fit != NULL) {
        // 如果剩余空间足够大，分割内存块
        if (best_fit->size >= size + sizeof(mem_block_t) + 8) {
            mem_block_t* new_block = (mem_block_t*)((uint8_t*)best_fit + sizeof(mem_block_t) + size);
            new_block->size = best_fit->size - size - sizeof(mem_block_t);
            new_block->used = 0;
            new_block->next = best_fit->next;
            
            best_fit->size = size;
            best_fit->next = new_block;
        }
        
        best_fit->used = 1;
        return (uint8_t*)best_fit + sizeof(mem_block_t);
    }
    
    LV_LOG_WARN("CCRAM内存不足! 请求大小: %lu", size);
    return NULL;
}

// 内存释放
void lvgl_ccram_free(void* ptr) {
    if (ptr == NULL) return;
    
    mem_block_t* block = (mem_block_t*)((uint8_t*)ptr - sizeof(mem_block_t));
    block->used = 0;
    
    // 合并相邻的空闲块
    mem_block_t* current = heap_start;
    while (current != NULL && current->next != NULL) {
        if (!current->used && !current->next->used) {
            // 计算当前块末尾地址
            uint8_t* current_end = (uint8_t*)current + sizeof(mem_block_t) + current->size;
            
            // 如果当前块末尾正好是下一个块的开头，则可以合并
            if ((uint8_t*)current->next == current_end) {
                current->size += sizeof(mem_block_t) + current->next->size;
                current->next = current->next->next;
                // 继续检查，可能还有更多相邻块
                continue;
            }
        }
        current = current->next;
    }
}

// 内存重新分配
void* lvgl_ccram_realloc(void* ptr, size_t new_size) {
    if (ptr == NULL) {
        return lvgl_ccram_malloc(new_size);
    }
    
    if (new_size == 0) {
        lvgl_ccram_free(ptr);
        return NULL;
    }
    
    mem_block_t* block = (mem_block_t*)((uint8_t*)ptr - sizeof(mem_block_t));
    
    // 如果原块足够大，直接返回
    if (block->size >= new_size) {
        return ptr;
    }
    
    // 分配新内存并复制数据
    void* new_ptr = lvgl_ccram_malloc(new_size);
    if (new_ptr != NULL) {
        size_t copy_size = (block->size < new_size) ? block->size : new_size;
        memcpy(new_ptr, ptr, copy_size);
        lvgl_ccram_free(ptr);
    }
    
    return new_ptr;
}
