#ifndef APP_AES_IMG_H
#define APP_AES_IMG_H
#if 0
/**
 * @file app_aes_img.h
 * @brief 解析"加密 app 镜像"并演示硬件 AES 解密的示例 (接口说明)
 * @date 2026-07-27
 *
 * ============================================================================
 * 背景: 二级 bootloader 是如何知道 app 是加密镜像, 并启动硬件解密的?
 * ----------------------------------------------------------------------------
 * 1) 加密镜像由打包工具在镜像「头」(struct image_header_enc) 里写入两段关键信息:
 *      - flags: 置位 DFU_FLAG_ENC (bit0) 表示本镜像已加密
 *      - key  : 一段「被根密钥 CBC 加密过的镜像密钥」(image key), 不是明文
 *    正文部分则使用「镜像密钥 + CTR 模式」整段加密。
 *
 * 2) 二级 bootloader 启动镜像前 (example/boot_loader/.../board/main.c):
 *      if (img_hdr->flags & DFU_FLAG_ENC) { ...启动硬件解密... }
 *    即: 只要读头、判 flags 这一位, 就知道 app 是否加密。
 *
 * 3) 硬件解密有两条路径 (bootloader 依据镜像加载到 XIP flash 还是 RAM 选择):
 *    a) XIP 路径 (镜像直接原地运行在 flash):
 *         - 用 eFuse 根密钥在安全上下文里解包出「明文镜像密钥」灌入 flash 控制器
 *           (sifli_hw_init_xip_key(): __HAL_SYSCFG_SET_SECURITY(); HAL_AES ... CBC;)
 *         - HAL_FLASH_NONCE_CFG / HAL_FLASH_AES_CFG 打开 flash 的「实时(on-the-fly)解密」
 *         - CPU 取指时硬件自动解密, 软件无感。
 *    b) RAM 路径 (镜像要先拷到 RAM 再解密):
 *         - 先 CBC 解包出明文镜像密钥:  sifli_hw_dec_key()
 *         - 再用该密钥 + CTR 分块解密正文: sifli_hw_dec()
 *           CTR 计数器由 eFuse 的 SIG_HASH 作基, 每 16 字节 +1 (dfu_get_counter())。
 *
 * 本模块把「检测 + RAM 路径解密」完整复刻成一个可在 MSH 里敲命令触发的示例,
 * 并额外提供一个「纯 RAM 自包含 demo」(不依赖真实 flash/eFuse) 验证硬件可用。
 *
 * ============================================================================
 * eFuse 布局 (与安全启动/解密相关的字段, 详见 example/boot_loader/.../board/efuse.c)
 * ----------------------------------------------------------------------------
 * eFuse 按 bank 组织, 每个 bank = 256 bit = 32 字节 (HAL_EFUSE_BANK_SIZE);
 * 与安全启动相关的字段落在 bank0 与 bank3:
 *   - bank0: UID(偏移0, 充当 CBC 解包镜像密钥的 IV)
 *            / SIG_HASH(偏移128, 充当 CTR 计数器基)
 *            / SECURE·SECEN(偏移192, 安全启动使能位) 等芯片配置位
 *   - bank3: ROOT 根密钥(偏移768, 仅 bootloader 安全上下文可读, 用于 CBC 解包镜像密钥)
 *   普通 app 读 ROOT 会得到全 0, 只有 __HAL_SYSCFG_SET_SECURITY() 后才能用硬件根密钥。
 * ============================================================================
 */

/* ==========================================================================
 * eFuse 安全字段定义 (与安全启动 / 镜像解密相关的 OTP 字段)
 * ----------------------------------------------------------------------------
 * 字段        偏移    所在 bank   用途
 * UID         0       bank0      芯片唯一 ID; 作为 CBC 解包镜像密钥的 IV
 * SIG_HASH    128     bank0      CTR 计数器基 (每 16 字节 +1, 见 dfu_get_counter)
 * SECURE      192     bank0      安全启动使能位 SECURE/SECEN;
 *                              bank0 同时含 SWDDIS(禁用调试)/PKGID(封装 ID)/SSEN 等芯片配置位
 * ROOT        768     bank3      AES 根密钥, 仅 bootloader 安全上下文可读;
 *                              用于 CBC 解包镜像密钥
 *
 * 说明:
 *   - 每个 bank = 256 bit = 32 字节 (HAL_EFUSE_BANK_SIZE)
 *   - 下列偏移为「整个 eFuse 空间的线性字节偏移」, 与
 *     example/boot_loader/.../board/efuse.c 保持一致
 * ========================================================================== */
#define SV_EFUSE_BANK_SIZE   32u   /* 每 bank 字节数 (256 bit) */

/* eFuse bank 编号 */
#define SV_EFUSE_BANK_0      0u
#define SV_EFUSE_BANK_3      3u

/* 各字段线性偏移 (字节) 与所在 bank / 用途 */
#define SV_EFUSE_OFFSET_UID      0    /* bank0: 芯片唯一 ID; 作为 CBC 解包镜像密钥的 IV */
#define SV_EFUSE_OFFSET_SIG_HASH 128  /* bank0: CTR 计数器基 (每 16 字节 +1, 见 dfu_get_counter) */
#define SV_EFUSE_OFFSET_SECURE   192  /* bank0: 安全启动使能位 SECURE/SECEN (含 SWDDIS/PKGID/SSEN 等配置位) */
#define SV_EFUSE_OFFSET_ROOT     768  /* bank3: AES 根密钥, 仅 bootloader 安全上下文可读; 用于 CBC 解包镜像密钥 */

/* SECURE 寄存器 (偏移 SV_EFUSE_OFFSET_SECURE, bank0) 内各配置位 */
#define SV_EFUSE_SECURE_SECEN  (1u << 0)  /* SECEN : 安全启动使能位 */
#define SV_EFUSE_SECURE_SWDDIS (1u << 1)  /* SWDDIS: 禁用 SWD 调试 */
#define SV_EFUSE_SECURE_SSEN   (1u << 2)  /* SSEN  : 安全存储使能 */

/* ==========================================================================
 * 包含头文件 (Include Headers)
 *   common_typedefs.h: 用户规范 - 打印 log 必须包含, 并定义 sv_int32_t 等类型
 * ========================================================================== */
#include "common_typedefs.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 解析指定物理地址处的 app 镜像头, 判断是否为"加密镜像",
 *        并在加密时演示如何借助 eFuse 中的根密钥 / UID 还原镜像密钥,
 *        以及用 CTR 模式驱动硬件 AES 解密首块。
 *
 * 这是"二级 bootloader 如何知道 app 加密了 + 如何启动硬件解密"的最小可运行示例:
 *   - 是否加密: 读镜像头的 flags, 判断 bit0 (DFU_FLAG_ENC)
 *   - 硬件解密: 用 eFuse 根密钥 CBC 解包出"镜像密钥", 再用镜像密钥 CTR 解密正文
 *
 * @param phys_addr 镜像头所在的物理地址 (XIP flash 映射地址, 如 0x080xxxxx)
 * @return 0 成功; 其它失败
 *
 * @note 在 app 正常运行态下, eFuse 根密钥通常处于安全区、无法直接读取
 *       (真实芯片需 __HAL_SYSCFG_SET_SECURITY() 安全上下文, 仅 bootloader 具备)。
 *       本函数会尝试读取, 若读不到则只演示"计数器构造"并提示走 bootloader 路径。
 */
sv_int32_t sv_aes_img_parse(sv_uint32_t phys_addr);

/**
 * @brief 自包含演示 (无需真实加密镜像):
 *        在 RAM 中构造一段"加密 app 镜像"(头 + 密文), 然后完整走一遍
 *        检测加密 -> 用根密钥 CBC 还原镜像密钥 -> 用镜像密钥 CTR 解密 的流程,
 *        并校验解密结果与原明文一致, 证明硬件 AES 解密链路打通。
 *
 * @return 0 成功; 其它失败
 */
sv_int32_t sv_aes_img_demo(void);

/**
 * @brief 模块初始化: 仅打印提示。MSH 命令在编译期已通过 MSH_CMD_EXPORT 导出。
 */
void sv_aes_img_init(void);

#ifdef __cplusplus
}
#endif
#endif
#endif /* APP_AES_IMG_H */
