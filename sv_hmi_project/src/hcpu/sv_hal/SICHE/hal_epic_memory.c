#include <rtthread.h>

#ifdef SV_EPIC_USE_BMEM
/*
 * Register the block memory pool used by the EPIC render list allocations.
 *
 * The driver allocates through epic_malloc -> app_malloc, which takes memory
 * from this pool first (SV_EPIC_USE_BMEM selects USING_BLOCK_MEM) and falls
 * back to the system heap / PSRAM cache heap when the pool can not satisfy the
 * request. No project side allocator hook is required any more.
 */
#include "drv_epic.h"
#include "app_bmem.h"
#include "mem_section.h"

#define SV_EPIC_BMEM_UNIT_SIZE 16
#define SV_EPIC_BMEM_RUN_SIZE RT_ALIGN(sizeof(drv_epic_operation) + sizeof(bmem_item_t) + sizeof(bmem_footer_t), SV_EPIC_BMEM_UNIT_SIZE)

L1_RET_BSS_SECT_BEGIN(sv_epic_bmem)
L1_RET_BSS_SECT(sv_epic_bmem, ALIGN(SV_EPIC_BMEM_UNIT_SIZE) static uint8_t sv_epic_bmem_storage[SV_EPIC_BMEM_CAPACITY * SV_EPIC_BMEM_RUN_SIZE]);
L1_RET_BSS_SECT_END

SECTION_ITEM_REGISTER(BMEM_SECTION_NAME, static const bmem_desc_t sv_epic_bmem_desc) =
{
    "bmem_epic_op", SV_EPIC_BMEM_UNIT_SIZE,
    sizeof(sv_epic_bmem_storage) / SV_EPIC_BMEM_UNIT_SIZE, sv_epic_bmem_storage
};
typedef char sv_epic_bmem_size_check[sizeof(drv_epic_operation) <= BMEM_MAX_ALLOC_SIZE ? 1 : -1];
#endif
