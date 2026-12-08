#include <board.h>
#include "bf0_mbox_common.h"
#include "sv_user_app.h"
#include <stdio.h>

int main(void)
{
    printf("[HCPUDBG] main entered\n");
    /* 启动 App 应用线程 (IPC 初始化在线程内部)
     * @note LCD / HMI 显示由 App 线程内的 app_hmi_init() 发起,
     *       统一走 Server → BSP → HAL 链路, 此处不再单独初始化
     */
    sv_app_init();

    return 0;
}
