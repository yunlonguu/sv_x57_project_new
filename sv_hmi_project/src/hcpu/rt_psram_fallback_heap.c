
#include <rtthread.h>
#include "mem_section.h"

#if defined(APP_RT_USE_PSRAM_FALLBACK_HEAP) && \
    defined(BSP_USING_PSRAM) && defined(RT_USING_MEMHEAP_AS_HEAP) && \
    defined(APP_RT_PSRAM_HEAP_SIZE_KILOBYTES) && (APP_RT_PSRAM_HEAP_SIZE_KILOBYTES > 0)

#define RT_PSRAM_FALLBACK_HEAP_SIZE \
    ((rt_size_t)APP_RT_PSRAM_HEAP_SIZE_KILOBYTES * 1024U)

L2_NON_RET_BSS_SECT_BEGIN(rt_psram_fallback_heap)
L2_NON_RET_BSS_SECT(rt_psram_fallback_heap,
                    ALIGN(RT_ALIGN_SIZE) static uint8_t rt_psram_fallback_heap_buffer[RT_PSRAM_FALLBACK_HEAP_SIZE]);
L2_NON_RET_BSS_SECT_END

static struct rt_memheap rt_psram_fallback_heap;

static int rt_psram_fallback_heap_init(void)
{
    rt_err_t err;

    err = rt_memheap_init(&rt_psram_fallback_heap, "rt_psram_fb",
                          rt_psram_fallback_heap_buffer, sizeof(rt_psram_fallback_heap_buffer));
    if (err != RT_EOK)
    {
        return err;
    }

    return rt_memheap_add_to_sys(&rt_psram_fallback_heap);
}
INIT_PREV_EXPORT(rt_psram_fallback_heap_init);

/* 判断指针是否属于本 PSRAM heap */
static rt_bool_t psram_ptr_valid(void *ptr)
{
    uint8_t *p = (uint8_t *)ptr;

    return (p >= rt_psram_fallback_heap_buffer) &&
           (p < (rt_psram_fallback_heap_buffer + sizeof(rt_psram_fallback_heap_buffer)));
}

void *app_psram_alloc(rt_size_t size)
{
    return rt_memheap_alloc(&rt_psram_fallback_heap, size);
}

void app_psram_free(void *ptr)
{
    if (ptr == RT_NULL)
    {
        return;
    }

    if (psram_ptr_valid(ptr))
    {
        rt_memheap_free(ptr);
    }
    else
    {
        /* 非本 heap 的指针（如 SRAM 分配）交给 rt_free */
        rt_free(ptr);
    }
}

void *app_psram_calloc(rt_size_t count, rt_size_t size)
{
    void *p = app_psram_alloc(count * size);

    if (p)
    {
        rt_memset(p, 0, count * size);
    }
    return p;
}

void *app_psram_realloc(void *ptr, rt_size_t size)
{
    if (ptr == RT_NULL)
    {
        return app_psram_alloc(size);
    }

    if (!psram_ptr_valid(ptr))
    {
        return rt_realloc(ptr, size);
    }

    return rt_memheap_realloc(&rt_psram_fallback_heap, ptr, size);
}

/* 覆盖 audio_mem_xxx weak 实现：音频大块全放 PSRAM，SRAM 留给 DMA */
void *audio_mem_malloc(uint32_t size)
{
    void *ptr = app_psram_alloc(size);

    RT_ASSERT(ptr);
    return ptr;
}

void audio_mem_free(void *ptr)
{
    app_psram_free(ptr);
}

void *audio_mem_calloc(uint32_t count, uint32_t size)
{
    void *ptr = app_psram_calloc(count, size);

    RT_ASSERT(ptr);
    return ptr;
}

void *audio_mem_realloc(void *mem_address, unsigned int newsize)
{
    return app_psram_realloc(mem_address, newsize);
}

#endif
