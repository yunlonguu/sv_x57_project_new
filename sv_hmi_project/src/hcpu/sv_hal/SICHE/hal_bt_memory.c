#include <rtthread.h>

#if defined(BT_PRIVATE_HEAP_SIZE) && BT_PRIVATE_HEAP_SIZE > 0 && !defined(BSP_USING_PC_SIMULATOR)
#include "bts2_type.h"
#include "bts2_mem.h"

#if BT_PRIVATE_HEAP_SIZE < 1024
#error "Bluetooth private heap must be at least 1024 bytes"
#endif

static struct rt_memheap bt_private_heap;
static void *bt_private_storage;

static int bt_private_heap_init(void)
{
    void *storage = rt_malloc(BT_PRIVATE_HEAP_SIZE);
    if (!storage) return -RT_ENOMEM;
    if (rt_memheap_init(&bt_private_heap, "bt_private", storage, BT_PRIVATE_HEAP_SIZE) != RT_EOK)
    {
        rt_free(storage);
        return -RT_ERROR;
    }
    bt_private_storage = storage;
    return RT_EOK;
}
INIT_PREV_EXPORT(bt_private_heap_init);

void *bt_mem_alloc(size_t size)
{
    void *ptr = RT_NULL;
    if (size == 0) return RT_NULL;
    if (bt_private_storage && size < BT_PRIVATE_HEAP_SIZE)
        ptr = rt_memheap_alloc(&bt_private_heap, size);
    return ptr ? ptr : rt_malloc(size);
}

void *bt_mem_calloc(size_t count, size_t size)
{
    void *ptr;
    if (count && size > (size_t)-1 / count) return RT_NULL;
    size *= count;
    ptr = bt_mem_alloc(size);
    if (ptr) rt_memset(ptr, 0, size);
    return ptr;
}

void bt_mem_free(void *ptr)
{
    rt_ubase_t address = (rt_ubase_t)ptr;
    rt_ubase_t start = (rt_ubase_t)bt_private_storage;
    if (!ptr) return;
    if (bt_private_storage && address >= start && address - start < BT_PRIVATE_HEAP_SIZE)
        rt_memheap_free(ptr);
    else
        rt_free(ptr);
}
#endif
