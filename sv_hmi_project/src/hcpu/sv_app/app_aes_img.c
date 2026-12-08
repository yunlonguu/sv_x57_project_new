/**
 * @file app_aes_img.c
 * @brief 解析"加密 app 镜像"并演示硬件 AES 解密的示例 (实现)
 * @date 2026-07-27
 *
 * @note 本模块的整体背景说明、AES 解密模型与 eFuse bank 布局已统一写入
 *       同目录头文件 app_aes_img.h, 此处仅保留与实现直接相关的注释。
 */

/* ==========================================================================
 * 包含头文件 (Include Headers)
 * ========================================================================== */
#include "app_aes_img.h"
#include "common_typedefs.h"   /* 用户规范: 打印 log 必须包含 */
#include "common_log.h"
#include "bf0_hal.h"            /* HAL_AES_init/run, HAL_EFUSE_Read, AES_MODE_*, AES_ENC/DEC */
#include "rtthread.h"           /* MSH_CMD_EXPORT */
#include <string.h>
#include <stdlib.h>             /* strtoul */
#include "common_typedefs.h"
#if 0
/* ==========================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ========================================================================== */

/* ---------- 镜像头字段布局 (必须与 SDK 的 dfu.h: struct image_header_enc 对齐) ----------
 * 注: 下列字段顺序/偏移须与实际 SDK 版本一致, 否则解析真实加密镜像会错位。
 *     本示例按 SiFli DFU 标准结构给出; 若你的 SDK 有差异, 请同步修改本结构。 */
#define SV_DFU_KEY_SIZE        16u   /* AES-128 镜像密钥长度 (字节) */
#define SV_DFU_UID_SIZE        16u   /* eFuse UID 长度 */
#define SV_DFU_SIG_HASH_SIZE   16u   /* eFuse SIG_HASH(用作 CTR 初始 IV 基) 长度 */
#define SV_DFU_IV_LEN          16u   /* AES IV 长度 */
#define SV_DFU_FLAG_ENC        (1u << 0)  /* 镜像加密标志位 (flags 的 bit0) */

#define SV_AES_BLOCK_SIZE      512u  /* 解密时每次处理的块大小 (与 bootloader 一致) */

/* eFuse 偏移定义见 app_aes_img.h (SV_EFUSE_OFFSET_UID / SIG_HASH / SECURE / ROOT),
 * 与 example/boot_loader/.../board/efuse.c 完全一致。 */

/* ---------- 二级 bootloader: flash_table 布局 / 镜像索引 (镜像 board ptab.h + SDK dfu.h) ----------
 * 下列常量/结构与平台强相关, 用于演示「二级 bootloader 如何在裸机里定位 app 镜像槽位」。
 * 具体数值须与目标板 ptab.h / SDK dfu.h 对齐; 此处以 sv_board_58x_hcpu 为例。 */
#define SV_FLASH_TABLE_START_ADDR   0x1C000000UL  /* flash_table(sec_configuration) 在 flash 中的地址 */
#define SV_FLASH_IMG_START_ADDR     0x14000000UL  /* app 镜像物理源地址 (ftab[HCPU].base) */
#define SV_FLASH_USER_CODE_START    0x60000000UL  /* app 的 XIP 运行地址 (ftab[HCPU].xip_base) */
#define SV_SEC_CONFIG_MAGIC         0x53444655UL  /* "SDFU": sec_configuration 魔数 */

/* 镜像索引 / CORE 枚举 (与 SDK dfu.h 对齐) */
#define SV_DFU_FLASH_IMG_HCPU   0
#define SV_DFU_FLASH_IMG_LCPU   1
#define SV_DFU_FLASH_IMG_BL     2
#define SV_DFU_FLASH_IMG_BOOT   3
#define SV_DFU_FLASH_IMG_IDX(x) ((x) & 0xF)   /* 镜像槽位在 imgs[] 中的下标 */
#define SV_CORE_HCPU            0
#define SV_CORE_BL              2
#define SV_CORE_MAX             4

/* ftab 分区描述符 (镜像 dfu.h: struct dfu_flash_info) */
typedef struct {
    sv_uint32_t base;     /* flash 中物理起始地址 */
    sv_uint32_t size;     /* 分区大小(字节) */
    sv_uint32_t xip_base; /* XIP 运行地址(与 base 不同 => 需地址重映射) */
    sv_uint32_t flags;
} sv_dfu_flash_info_t;

/* ==========================================================================
 * 私有类型定义 (Private Type Definitions)
 * ========================================================================== */

/**
 * @brief 加密镜像头 (镜像 SiFli DFU 的 struct image_header_enc)
 * @note  字段布局需与 SDK dfu.h 对齐, 见上方宏注释。
 */
typedef struct {
    sv_uint32_t magic;                       /* 镜像魔数 */
    sv_uint32_t load_addr;                   /* 加载地址 */
    sv_uint32_t length;                      /* 镜像(含头)总长度, 单位字节 */
    sv_uint32_t flags;                       /* 标志位: bit0 = SV_DFU_FLAG_ENC */
    sv_uint8_t  key[SV_DFU_KEY_SIZE];        /* 被根密钥 CBC 包装过的「镜像密钥」 */
    sv_uint8_t  iv[SV_DFU_IV_LEN];           /* 保留/初始 IV */
} sv_img_hdr_enc_t;

/**
 * @brief sec_configuration 镜像布局 (镜像 SDK dfu.h, 仅含 bootloader 实际访问的字段)
 * @note  真实 flash_table 在 flash 中的二进制布局必须与 SDK dfu.h 完全一致, 否则偏移错位。
 *        本结构仅作「二级 bootloader 如何定位 app 槽位」的布局说明与演示读取用。
 */
typedef struct {
    sv_uint32_t magic;                              /* SEC_CONFIG_MAGIC */
    sv_dfu_flash_info_t ftab[10];                   /* 各 flash 分区信息(基址/大小/XIP基址/标志) */
    sv_img_hdr_enc_t    imgs[16];                   /* 各镜像的加密头(含 flags/key), bootloader 取密钥处 */
    const sv_img_hdr_enc_t *running_imgs[SV_CORE_MAX]; /* 当前运行镜像指针(CORE_HCPU -> imgs[HCPU]) */
} sv_sec_configuration_t;

/**
 * @brief 自包含 demo 的上下文 (局部变量 >3 且均为本文件使用, 故用结构体统一管理)
 * @note  真实芯片上 root_key 存于 eFuse 安全区, 仅 bootloader 安全模式可读;
 *        此处用固定演示值替代, 以便不依赖真实硬件即可跑通整条解密链路。
 */
typedef struct {
    sv_uint8_t root_key[SV_DFU_KEY_SIZE];       /* 演示用"根密钥" */
    sv_uint8_t image_key[SV_DFU_KEY_SIZE];      /* 演示用"镜像密钥"(打包时随机生成) */
    sv_uint8_t uid[SV_DFU_UID_SIZE];            /* 演示用 UID, 充当 CBC 解镜像密钥的 IV */
    sv_uint8_t sig_hash[SV_DFU_SIG_HASH_SIZE];  /* 演示用 SIG_HASH, 充当 CTR 计数器基 */
    sv_uint8_t wrapped_key[SV_DFU_KEY_SIZE];    /* CBC 用根密钥包装后的密钥(写入镜像头) */
    sv_uint8_t body_plain[SV_AES_BLOCK_SIZE];   /* 原始明文 (模拟 app 代码) */
    sv_uint8_t body_cipher[SV_AES_BLOCK_SIZE];  /* 加密后的正文 */
    sv_uint8_t body_dec[SV_AES_BLOCK_SIZE];     /* 解密还原后的正文 */
    sv_img_hdr_enc_t hdr;                        /* 合成的加密镜像头 */
} sv_aes_img_demo_ctx_t;

/**
 * @brief 解析真实镜像时复用的临时缓冲区 (局部变量 >3, 用结构体统一管理)
 */
typedef struct {
    sv_uint8_t uid[SV_DFU_UID_SIZE];
    sv_uint8_t sig_hash[SV_DFU_SIG_HASH_SIZE];
    sv_uint8_t root_key[SV_DFU_KEY_SIZE];
    sv_uint8_t iv[SV_DFU_IV_LEN];
    sv_uint8_t image_key[SV_DFU_KEY_SIZE];
    sv_uint8_t blk[SV_AES_BLOCK_SIZE];
    sv_uint8_t dec[SV_AES_BLOCK_SIZE];
} sv_aes_img_parse_ctx_t;

/**
 * @brief 二级 bootloader 启动 app 的上下文 (局部变量 >3 且均为本文件使用, 用结构体统一管理)
 */
typedef struct {
    sv_uint8_t root_key[SV_DFU_KEY_SIZE];       /* 演示用"根密钥" */
    sv_uint8_t image_key_src[SV_DFU_KEY_SIZE];  /* 演示用"镜像密钥"(打包时随机生成) */
    sv_uint8_t uid[SV_DFU_UID_SIZE];            /* 演示用 UID, 充当 CBC 解镜像密钥的 IV */
    sv_uint8_t sig_hash[SV_DFU_SIG_HASH_SIZE];  /* 演示用 SIG_HASH, 充当 CTR 计数器基 */
    sv_uint8_t wrapped_key[SV_DFU_KEY_SIZE];    /* CBC 用根密钥包装后的密钥(写入镜像头) */
    sv_uint8_t img_key[SV_DFU_KEY_SIZE];        /* 还原出的明文镜像密钥 */
    sv_uint8_t iv[SV_DFU_IV_LEN];               /* CTR 计数器缓冲 */
    sv_uint8_t body_plain[SV_AES_BLOCK_SIZE];   /* 原始明文 (模拟 app 代码) */
    sv_uint8_t body_cipher[SV_AES_BLOCK_SIZE];  /* 加密后的正文 */
    sv_uint8_t dec_buf[SV_AES_BLOCK_SIZE];      /* 解密/加载缓冲(RAM 路径用) */
    sv_img_hdr_enc_t hdr;                        /* 合成的加密镜像头 */
} sv_aes_img_boot_ctx_t;

/* ==========================================================================
 * 私有函数声明 (Private Function Declarations)
 * ========================================================================== */

/* 构造 CTR 模式的初始计数器 (镜像 bootloader 的 dfu_get_counter) */
static sv_uint8_t *sv_aes_img_make_ctr(sv_uint8_t *iv_buf,
                                       const sv_uint8_t *sig_hash,
                                       sv_uint32_t init_offset);

/* CTR 模式加/解密 (镜像 bootloader 的 sifli_hw_dec): 分块处理, 每块重建计数器
 * 注: key/in 用非 const, 以匹配 HAL_AES_init/run 的参数类型, 避免丢 const 告警 */
static sv_uint32_t sv_aes_img_crypt_ctr(sv_uint32_t op,
                                        sv_uint8_t *key,
                                        sv_uint8_t *in,
                                        sv_uint8_t *out,
                                        sv_uint32_t size,
                                        sv_uint32_t init_offset,
                                        const sv_uint8_t *sig_hash);

/* 用根密钥 CBC 解包出明文镜像密钥 (镜像 bootloader 的 sifli_hw_dec_key) */
static void sv_aes_img_unwrap_key(sv_uint8_t *wrapped_key,
                                  sv_uint8_t *plain_key,
                                  sv_uint8_t *root_key,
                                  sv_uint8_t *uid);

/* 用根密钥 CBC 包装镜像密钥 (供 demo 构造"加密镜像头"使用) */
static void sv_aes_img_wrap_key(sv_uint8_t *image_key,
                                sv_uint8_t *wrapped_key,
                                sv_uint8_t *root_key,
                                sv_uint8_t *uid);

/* 判断缓冲区是否全 0 (用于判断 eFuse 根密钥是否可读到有效值) */
static sv_uint32_t sv_aes_img_is_zero(const sv_uint8_t *buf, sv_uint32_t len);

/* 跳转到 app (镜像 bootloader 的 run_img): 设置 SP/PC 后交出 CPU 控制权 */
static void sv_aes_img_run_img(sv_uint32_t dest);

/* 二级 bootloader 启动 app 的完整裸机流程(识别加密 + 解密 + 跳转) */
sv_int32_t sv_aes_img_boot_app(sv_uint32_t real_jump);

/* ==========================================================================
 * 私有函数实现 (Private Function Implementations)
 * ========================================================================== */

/**
 * @brief 构造 CTR 模式的初始计数器 (镜像 bootloader 的 dfu_get_counter)
 * @details
 *   CTR 计数器 = SIG_HASH(16字节) 作基, 低 8 字节清零,
 *   高 4 字节填入 (offset >> 4), 即每 16 字节明文计数器 +1。
 *   这与 bootloader 完全一致, 因此解密出的数据与加密时一一对应。
 */
static sv_uint8_t *sv_aes_img_make_ctr(sv_uint8_t *iv_buf,
                                       const sv_uint8_t *sig_hash,
                                       sv_uint32_t init_offset)
{
    sv_int32_t i;
    sv_uint32_t offset = init_offset;

    /* 用 SIG_HASH 填充满 16 字节 IV */
    memcpy(iv_buf, sig_hash, SV_DFU_SIG_HASH_SIZE);
    /* 低 8 字节清零: CTR 计数只使用高 8 字节的部分位 */
    memset(&iv_buf[8], 0, 8);

    offset >>= 4;   /* Counter 每 16 字节自增 1 */
    for (i = 15; i >= 12 && offset > 0; i--, offset >>= 8)
    {
        iv_buf[i] = (sv_uint8_t)(offset & 0xFF);
    }
    return iv_buf;
}

/**
 * @brief CTR 模式分块加/解密 (镜像 bootloader 的 sifli_hw_dec)
 * @param op   AES_ENC 加密 / AES_DEC 解密
 * @note  每次调用 HAL_AES_init 重建 IV(计数器), 因此可处理任意长度的整段数据。
 */
static sv_uint32_t sv_aes_img_crypt_ctr(sv_uint32_t op,
                                        sv_uint8_t *key,
                                        sv_uint8_t *in,
                                        sv_uint8_t *out,
                                        sv_uint32_t size,
                                        sv_uint32_t init_offset,
                                        const sv_uint8_t *sig_hash)
{
    sv_uint32_t offset = 0;
    ALIGN(4) sv_uint8_t block[SV_AES_BLOCK_SIZE];
    ALIGN(4) sv_uint8_t iv[SV_DFU_IV_LEN];

    while (offset < size)
    {
        sv_uint32_t len = (size - offset) < SV_AES_BLOCK_SIZE
                          ? (size - offset) : SV_AES_BLOCK_SIZE;

        memcpy(block, in + offset, len);

        /* 高 4 字节放入 (init_offset + offset) >> 4 构造的计数器 */
        sv_aes_img_make_ctr(iv, sig_hash, init_offset + offset);

        /* CTR 模式: 用镜像密钥 + 计数器中把整块解密 */
        HAL_AES_init((sv_uint32_t *)key, SV_DFU_KEY_SIZE, (sv_uint32_t *)iv, AES_MODE_CTR);
        HAL_AES_run(op, block, out + offset, (sv_int32_t)len);

        offset += len;
    }
    return offset;
}

/**
 * @brief 用根密钥 CBC 解包出明文镜像密钥 (镜像 bootloader 的 sifli_hw_dec_key)
 * @note  真实芯片上 key(NULL 传入 HAL) 表示使用硬件安全根密钥,
 *        且必须在 __HAL_SYSCFG_SET_SECURITY() 安全上下文。
 *        此处 demo/解析用从 eFuse 读到的 root_key 直接 CBC 解密, 效果等价。
 */
static void sv_aes_img_unwrap_key(sv_uint8_t *wrapped_key,
                                  sv_uint8_t *plain_key,
                                  sv_uint8_t *root_key,
                                  sv_uint8_t *uid)
{
    HAL_AES_init((sv_uint32_t *)root_key, SV_DFU_KEY_SIZE, (sv_uint32_t *)uid, AES_MODE_CBC);
    HAL_AES_run(AES_DEC, (sv_uint8_t *)wrapped_key, plain_key, (sv_int32_t)SV_DFU_KEY_SIZE);
}

/**
 * @brief 用根密钥 CBC 包装镜像密钥 (供 demo 构造加密镜像头; 真实打包工具完成)
 */
static void sv_aes_img_wrap_key(sv_uint8_t *image_key,
                                sv_uint8_t *wrapped_key,
                                sv_uint8_t *root_key,
                                sv_uint8_t *uid)
{
    HAL_AES_init((sv_uint32_t *)root_key, SV_DFU_KEY_SIZE, (sv_uint32_t *)uid, AES_MODE_CBC);
    HAL_AES_run(AES_ENC, (sv_uint8_t *)image_key, wrapped_key, (sv_int32_t)SV_DFU_KEY_SIZE);
}

static sv_uint32_t sv_aes_img_is_zero(const sv_uint8_t *buf, sv_uint32_t len)
{
    sv_uint32_t i;
    for (i = 0; i < len; i++)
    {
        if (buf[i] != 0)
        {
            return 0;
        }
    }
    return 1;
}

/* ==========================================================================
 * 公共函数实现 (Public Function Implementations)
 * ========================================================================== */

/**
 * @brief 自包含演示: 在 RAM 里造一段"加密 app 镜像", 再完整解密校验。
 */
sv_int32_t sv_aes_img_demo(void)
{
    sv_uint32_t i;
    sv_int32_t match;

    /* 演示用固定密钥/UID/SIG_HASH (真实芯片中来自 eFuse/打包工具) */
    static const sv_uint8_t s_demo_root_key[SV_DFU_KEY_SIZE] = {
        0x32, 0x31, 0x35, 0x31, 0x43, 0x32, 0x34, 0x41,
        0x35, 0x32, 0x32, 0x32, 0x46, 0x45, 0x41, 0x31,
    };
    static const sv_uint8_t s_demo_uid[SV_DFU_UID_SIZE] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
    };
    static const sv_uint8_t s_demo_sig_hash[SV_DFU_SIG_HASH_SIZE] = {
        0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6, 0x07, 0x18,
        0x29, 0x3a, 0x4b, 0x5c, 0x6d, 0x7e, 0x8f, 0x90,
    };
    static const sv_uint8_t s_demo_image_key[SV_DFU_KEY_SIZE] = {
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10,
    };

    /* 局部变量 >3 且本文件使用, 统一用结构体管理 */
    ALIGN(4) sv_aes_img_demo_ctx_t ctx;
    memset(&ctx, 0, sizeof(ctx));

    memcpy(ctx.root_key, s_demo_root_key, SV_DFU_KEY_SIZE);
    memcpy(ctx.uid, s_demo_uid, SV_DFU_UID_SIZE);
    memcpy(ctx.sig_hash, s_demo_sig_hash, SV_DFU_SIG_HASH_SIZE);
    memcpy(ctx.image_key, s_demo_image_key, SV_DFU_KEY_SIZE);

    /* 1) 造一段"明文 app 正文" */
    for (i = 0; i < SV_AES_BLOCK_SIZE; i++)
    {
        ctx.body_plain[i] = (sv_uint8_t)(i ^ 0x5A);
    }

    /* 2) 用根密钥 CBC 把"镜像密钥"包装后写入镜像头 (对应打包工具行为) */
    sv_aes_img_wrap_key(ctx.image_key, ctx.wrapped_key, ctx.root_key, ctx.uid);

    /* 3) 用"镜像密钥 + CTR"加密正文, 得到 flash 上真正存储的密文 */
    sv_aes_img_crypt_ctr(AES_ENC, ctx.image_key,
                         ctx.body_plain, ctx.body_cipher,
                         SV_AES_BLOCK_SIZE, 0, ctx.sig_hash);

    /* 4) 组装"加密镜像头": flags 置 ENC, key 写入包装后的镜像密钥 */
    ctx.hdr.magic     = 0x12345678;
    ctx.hdr.load_addr = 0x08000000;
    ctx.hdr.length    = (sv_uint32_t)(sizeof(sv_img_hdr_enc_t) + SV_AES_BLOCK_SIZE);
    ctx.hdr.flags     = SV_DFU_FLAG_ENC;
    memcpy(ctx.hdr.key, ctx.wrapped_key, SV_DFU_KEY_SIZE);
    memcpy(ctx.hdr.iv, ctx.sig_hash, SV_DFU_IV_LEN);

    SV_LOG_INFO("sv_aes_img_demo: built encrypted image (hdr.flags=0x%08X, len=%u)",
                ctx.hdr.flags, ctx.hdr.length);

    /* ===================== 以下进入"bootloader/解析"视角 ===================== */

    /* 5) 判加密标志 (二级 bootloader 就是这一步知道 app 加密了) */
    if ((ctx.hdr.flags & SV_DFU_FLAG_ENC) == 0)
    {
        SV_LOG_INFO("sv_aes_img_demo: NOT encrypted? unexpected");
        return -1;
    }

    /* 6) 用根密钥 CBC 还原出明文镜像密钥 (sifli_hw_dec_key 等价步骤) */
    sv_uint8_t rec_key[SV_DFU_KEY_SIZE];
    sv_aes_img_unwrap_key(ctx.hdr.key, rec_key, ctx.root_key, ctx.uid);

    /* 7) 用明文镜像密钥 + CTR 解密正文 (sifli_hw_dec 等价步骤) */
    sv_aes_img_crypt_ctr(AES_DEC, rec_key,
                         ctx.body_cipher, ctx.body_dec,
                         SV_AES_BLOCK_SIZE, 0, ctx.hdr.iv);

    /* 8) 校验解密结果与原明文一致 */
    match = memcmp(ctx.body_plain, ctx.body_dec, SV_AES_BLOCK_SIZE);
    if (match == 0)
    {
        SV_LOG_INFO("sv_aes_img_demo: PASS - HW AES decrypt chain verified (plain == decrypted)");
        return 0;
    }
    else
    {
        SV_LOG_INFO("sv_aes_img_demo: FAIL - decrypted mismatch (match=%d)", match);
        return -1;
    }
}

/**
 * @brief 解析真实物理地址处的加密 app 镜像, 演示硬件解密启动过程。
 */
sv_int32_t sv_aes_img_parse(sv_uint32_t phys_addr)
{
    sv_img_hdr_enc_t hdr;

    if (phys_addr == 0)
    {
        SV_LOG_INFO("sv_aes_img_parse: invalid phys_addr (0)");
        return -1;
    }

    /* 1) 读出镜像头 (XIP flash 已内存映射, 直接按地址拷贝避免对齐问题) */
    memcpy(&hdr, (const void *)(sv_uint32_t)phys_addr, sizeof(hdr));

    SV_LOG_INFO("sv_aes_img_parse: magic=0x%08X length=%u flags=0x%08X",
                hdr.magic, hdr.length, hdr.flags);

    /* 2) 二级 bootloader 就是靠这一位知道 app 是否加密 */
    if ((hdr.flags & SV_DFU_FLAG_ENC) == 0)
    {
        SV_LOG_INFO("sv_aes_img_parse: image is NOT encrypted, no HW decrypt needed");
        return 0;
    }
    SV_LOG_INFO("sv_aes_img_parse: image IS encrypted -> bootloader starts HW AES decrypt");

    /* 局部变量 >3 且本文件使用, 统一用结构体管理 */
    ALIGN(4) sv_aes_img_parse_ctx_t p;
    memset(&p, 0, sizeof(p));

    /* 3) 读 eFuse 中的 UID / SIG_HASH / 根密钥 (用于还原镜像密钥 + 构造 CTR 计数器) */
    sv_int32_t r_uid  = HAL_EFUSE_Read(SV_EFUSE_OFFSET_UID, p.uid, SV_DFU_UID_SIZE);
    sv_int32_t r_sig  = HAL_EFUSE_Read(SV_EFUSE_OFFSET_SIG_HASH, p.sig_hash, SV_DFU_SIG_HASH_SIZE);
    sv_int32_t r_root = HAL_EFUSE_Read(SV_EFUSE_OFFSET_ROOT, p.root_key, SV_DFU_KEY_SIZE);
    SV_LOG_INFO("sv_aes_img_parse: efuse read uid=%d sig_hash=%d root=%d",
                r_uid, r_sig, r_root);

    /* 4) 构造 CTR 初始计数器 (与 bootloader dfu_get_counter(0) 一致) */
    sv_aes_img_make_ctr(p.iv, p.sig_hash, 0);

    /* 5) 还原镜像密钥 + 解密首块。
     *    真实流程在 bootloader 安全模式(__HAL_SYSCFG_SET_SECURITY)下用硬件根密钥 CBC 解包;
     *    app 常态下根密钥通常不可直接读, 因此此处先判断是否可读到有效根密钥。 */
    if (r_root == (sv_int32_t)SV_DFU_KEY_SIZE &&
        (sv_aes_img_is_zero(p.root_key, SV_DFU_KEY_SIZE) == 0))
    {
        /* app 态能读到根密钥: 直接演示 CBC 解包 + CTR 解密首块 */
        sv_aes_img_unwrap_key(hdr.key, p.image_key, p.root_key, p.uid);
        SV_LOG_INFO("sv_aes_img_parse: image key recovered (CBC with root key)");

        memcpy(p.blk, (const void *)(phys_addr + sizeof(hdr)), SV_AES_BLOCK_SIZE);
        sv_aes_img_crypt_ctr(AES_DEC, p.image_key,
                             p.blk, p.dec, SV_AES_BLOCK_SIZE, 0, p.sig_hash);
        SV_LOG_INFO("sv_aes_img_parse: first block decrypted (CTR), ready to run");
    }
    else
    {
        /* 安全芯片常态下根密钥不可读, 此为预期现象。
         * 此时只有 bootloader(安全上下文)能完成解包与解密, app 侧仅能构造计数器。 */
        SV_LOG_INFO("sv_aes_img_parse: root key NOT accessible in app normal mode (expected on secure chip)");
        SV_LOG_INFO("sv_aes_img_parse: real unwrap/decrypt is done by bootloader in __HAL_SYSCFG_SET_SECURITY()");
    }

    return 0;
}

/**
 * @brief 跳转到 app (镜像 bootloader 的 run_img)
 * @details 与 example/boot_loader/.../board/main.c 的 run_img 完全一致:
 *   直接从 app 运行地址(dest)取第 0 字作 SP、第 1 字作 PC, 从而把 CPU 控制权交给 app。
 * @note  此函数一旦执行, 当前程序(含 RTOS)即被 app 接管; 仅在真实裸机 bootloader 中调用。
 */
static void sv_aes_img_run_img(sv_uint32_t dest)
{
    __asm("LDR SP, [%0]" :: "r"(dest));
    __asm("LDR PC, [%0, #4]" :: "r"(dest));
}

/**
 * @brief 二级 bootloader 启动 app 的「裸机」完整流程演示
 * @param real_jump  0 = 仅演示流程(不真正跳转, 避免冲掉当前 RTOS);
 *                   1 = 演示结束后真正执行 run_img() 跳转(仅应在真实裸机 bootloader 中使用)
 * @details 完整复刻 example/boot_loader/.../board/main.c 的 dfu_boot_img_in_flash():
 *   1) 定位 flash_table(sec_configuration), 取得 app 镜像的 src / dest
 *   2) 读 app 的加密镜像头, 判 flags 的 DFU_FLAG_ENC 位 -> 识别 app 是否加密
 *   3) 用 eFuse 根密钥 CBC 解包出明文镜像密钥
 *   4) 依据 XIP(原地运行) 还是 RAM 启动, 选择「实时解密」或「拷到 RAM 后 CTR 解密」
 *   5) run_img(dest) 跳转
 */
sv_int32_t sv_aes_img_boot_app(sv_uint32_t real_jump)
{
    sv_uint32_t i;
    sv_uint32_t is_xip;
    sv_uint32_t src;
    sv_uint32_t dest;
    sv_int32_t  match;
    sv_uint8_t  rec_key[SV_DFU_KEY_SIZE];     /* 解包还原出的明文镜像密钥 */

    /* 演示用固定密钥/UID/SIG_HASH (真实芯片中来自 eFuse/打包工具) */
    static const sv_uint8_t s_demo_root_key[SV_DFU_KEY_SIZE] = {
        0x32, 0x31, 0x35, 0x31, 0x43, 0x32, 0x34, 0x41,
        0x35, 0x32, 0x32, 0x32, 0x46, 0x45, 0x41, 0x31,
    };
    static const sv_uint8_t s_demo_uid[SV_DFU_UID_SIZE] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
    };
    static const sv_uint8_t s_demo_sig_hash[SV_DFU_SIG_HASH_SIZE] = {
        0xa1, 0xb2, 0xc3, 0xd4, 0xe5, 0xf6, 0x07, 0x18,
        0x29, 0x3a, 0x4b, 0x5c, 0x6d, 0x7e, 0x8f, 0x90,
    };
    static const sv_uint8_t s_demo_image_key[SV_DFU_KEY_SIZE] = {
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10,
    };

    /* 局部变量 >3 且本文件使用, 统一用结构体管理 */
    ALIGN(4) sv_aes_img_boot_ctx_t b;
    memset(&b, 0, sizeof(b));

    memcpy(b.root_key, s_demo_root_key, SV_DFU_KEY_SIZE);
    memcpy(b.uid, s_demo_uid, SV_DFU_UID_SIZE);
    memcpy(b.sig_hash, s_demo_sig_hash, SV_DFU_SIG_HASH_SIZE);
    memcpy(b.image_key_src, s_demo_image_key, SV_DFU_KEY_SIZE);

    SV_LOG_INFO("============================================================");
    SV_LOG_INFO("sv_aes_img_boot_app: [二级 bootloader 启动 app 裸机流程]");
    SV_LOG_INFO("============================================================");

    /* ---------- 步骤 1: 定位 flash_table, 取得 app 的 src / dest ---------- */
    SV_LOG_INFO("[1] 定位 flash_table(sec_configuration) @0x%08X",
                (sv_uint32_t)SV_FLASH_TABLE_START_ADDR);
    {
        /* 真实 bootloader 中 sec_config_cache 已在 boot 早期从 flash 读入;
         * 这里直接从 flash 地址读魔数, 验证表存在且可读。 */
        sv_uint32_t tbl_magic = 0;
        memcpy(&tbl_magic, (const void *)(sv_uint32_t)SV_FLASH_TABLE_START_ADDR, sizeof(tbl_magic));
        if (tbl_magic == SV_SEC_CONFIG_MAGIC)
        {
            SV_LOG_INFO("    flash_table 魔数匹配 (0x%08X), 表存在且可读", tbl_magic);
        }
        else
        {
            SV_LOG_INFO("    flash_table 魔数=0x%08X (不匹配/当前环境不可读), 下面用自包含镜像演示",
                        tbl_magic);
        }
    }
    /* src: app 镜像在 flash 中的物理源地址; dest: app 的运行地址
     * 真实 bootloader 取自 sec_config.ftab[flashid].base / .xip_base
     * (flashid 由 running_imgs[CORE_HCPU] 指针反推得到, 对 HCPU app 即 ftab[4]) */
    src  = (sv_uint32_t)SV_FLASH_IMG_START_ADDR;
    dest = (sv_uint32_t)SV_FLASH_USER_CODE_START;
    is_xip = (src != dest) ? 1u : 0u;
    SV_LOG_INFO("    app src=0x%08X, dest=0x%08X, %s启动", src, dest,
                is_xip ? "XIP(原地)" : "RAM");

    /* ---------- 步骤 2: 构造/读取 app 加密镜像头, 识别是否加密 ---------- */
    /* 真实情景: img_hdr = &sec_config.imgs[DFU_FLASH_IMG_IDX(DFU_FLASH_IMG_HCPU)];
     * 这里用自包含镜像等价替代, 以便不依赖真实 flash 即可跑通整条链。 */
    SV_LOG_INFO("[2] 构造加密 app 镜像(头+正文), 写入 ENC 标志与包装后的镜像密钥");
    for (i = 0; i < SV_AES_BLOCK_SIZE; i++)
    {
        b.body_plain[i] = (sv_uint8_t)(i ^ 0x5A);
    }
    sv_aes_img_wrap_key(b.image_key_src, b.wrapped_key, b.root_key, b.uid);  /* 根密钥 CBC 包装镜像密钥 */
    sv_aes_img_crypt_ctr(AES_ENC, b.image_key_src,
                         b.body_plain, b.body_cipher,
                         SV_AES_BLOCK_SIZE, 0, b.sig_hash);                  /* 镜像密钥+CTR 加密正文 */
    b.hdr.magic     = 0x12345678;
    b.hdr.load_addr = dest;
    b.hdr.length    = (sv_uint32_t)(sizeof(sv_img_hdr_enc_t) + SV_AES_BLOCK_SIZE);
    b.hdr.flags     = SV_DFU_FLAG_ENC;
    memcpy(b.hdr.key, b.wrapped_key, SV_DFU_KEY_SIZE);
    memcpy(b.hdr.iv, b.sig_hash, SV_DFU_IV_LEN);

    /* 二级 bootloader 就是靠 flags 这一位知道 app 加密了 (main.c: if (img_hdr->flags & DFU_FLAG_ENC)) */
    if ((b.hdr.flags & SV_DFU_FLAG_ENC) == 0)
    {
        SV_LOG_INFO("    app 未加密 -> 直接拷贝/重映射后 run_img, 无需解密");
        if (real_jump)
        {
            sv_aes_img_run_img(dest);
        }
        return 0;
    }
    SV_LOG_INFO("    flags & DFU_FLAG_ENC != 0 -> app 已加密, 启动硬件解密");

    /* ---------- 步骤 3: 用 eFuse 根密钥 CBC 解包出明文镜像密钥 ---------- */
    /* 真实 bootloader: sifli_hw_dec_key(key, plain, size) 内部 HAL_AES_init(NULL,...) 由硬件
     * 自动取 eFuse ROOT 区(768)根密钥, 用 UID 作 IV 做 CBC 解密。 */
    SV_LOG_INFO("[3] 用根密钥 CBC 解包 imgs[HCPU].key -> 明文镜像密钥");
    sv_aes_img_unwrap_key(b.hdr.key, rec_key, b.root_key, b.uid);
    memcpy(b.img_key, rec_key, SV_DFU_KEY_SIZE);

    /* ---------- 步骤 4: 依据 XIP / RAM 选择解密路径 ---------- */
    if (is_xip)
    {
        /* ===== XIP 路径: app 原地运行在 flash, CPU 取指时硬件实时解密 ===== */
        SV_LOG_INFO("[4a] XIP 路径: 配置 flash 控制器「实时(on-the-fly)解密」");
        SV_LOG_INFO("     sifli_hw_init_xip_key(key);  // 根密钥解包镜像密钥, 灌入 flash AES 引擎");
        SV_LOG_INFO("     HAL_FLASH_NONCE_CFG(handle, dest, dest+len, dfu_get_counter(0));");
        SV_LOG_INFO("     HAL_FLASH_ALIAS_CFG(handle, dest, len, src-dest);  // 地址重映射");
        SV_LOG_INFO("     HAL_FLASH_AES_CFG(handle, 1);  // 打开实时解密");
#if defined(SV_AES_IMG_HW_XIP)
        /* 以下为真实裸机环境才会编译/执行的硬件配置(应用工程默认不链接, 故默认关闭) */
        {
            static uint8_t xip_key[SV_DFU_KEY_SIZE];
            memcpy(xip_key, b.hdr.key, sizeof(xip_key));
            sifli_hw_init_xip_key(xip_key);
            HAL_FLASH_NONCE_CFG(boot_handle, dest, dest + b.hdr.length,
                                sv_aes_img_make_ctr(b.iv, b.sig_hash, 0));
            HAL_FLASH_ALIAS_CFG(boot_handle, dest, b.hdr.length, (int32_t)(src - dest));
            HAL_FLASH_AES_CFG(boot_handle, 1);
        }
#endif
        /* 演示: 对首块做一次 CTR 解密, 证明镜像密钥还原正确(真实 XIP 由硬件逐条取指解密) */
        sv_aes_img_crypt_ctr(AES_DEC, b.img_key,
                             b.body_cipher, b.dec_buf, SV_AES_BLOCK_SIZE, 0, b.hdr.iv);
        match = memcmp(b.body_plain, b.dec_buf, SV_AES_BLOCK_SIZE);
        SV_LOG_INFO("     首块解密校验: %s", (match == 0) ? "PASS" : "FAIL");
    }
    else
    {
        /* ===== RAM 路径: 先把加密镜像拷到 RAM, 再用 CTR 解密(原地) ===== */
        SV_LOG_INFO("[4b] RAM 路径: 拷加密镜像到 RAM(0x%08X)后 CTR 解密", dest);
        SV_LOG_INFO("     g_flash_read(src, dest, len);  // 加密正文拷入 RAM");
        SV_LOG_INFO("     sifli_hw_dec(img_key, dest, dest, len, 0);  // CTR 原地解密");
        memcpy(b.dec_buf, b.body_cipher, SV_AES_BLOCK_SIZE);   /* 模拟"拷到 RAM" */
        sv_aes_img_crypt_ctr(AES_DEC, b.img_key,
                             b.dec_buf, b.dec_buf, SV_AES_BLOCK_SIZE, 0, b.hdr.iv);
        match = memcmp(b.body_plain, b.dec_buf, SV_AES_BLOCK_SIZE);
        SV_LOG_INFO("     解密校验: %s", (match == 0) ? "PASS" : "FAIL");
    }

    /* ---------- 步骤 5: 跳转 app ---------- */
    SV_LOG_INFO("[5] 跳转 app: run_img(dest=0x%08X)", dest);
    if (real_jump)
    {
        SV_LOG_INFO("    >> 真正跳转 (仅裸机 bootloader 应执行, 会交出 CPU 控制权)");
        sv_aes_img_run_img(dest);
    }
    else
    {
        SV_LOG_INFO("    (演示模式: 不真正跳转; 传入 real_jump=1 才会执行 run_img)");
    }
    return 0;
}

void sv_aes_img_init(void)
{
    SV_LOG_INFO("sv_aes_img_init: module ready, try 'aes_img demo' / 'aes_img parse <addr>' / 'aes_img boot'");
}

/* ==========================================================================
 * MSH 命令 (Shell 触发)
 *   aes_img demo                          -> 自包含加解密链路验证
 *   aes_img parse <phys_addr>             -> 解析真实地址处的加密镜像
 *   aes_img boot [real_jump]              -> 二级 bootloader 启动 app 裸机流程
 * ========================================================================== */
static int cmd_aes_img(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "demo") == 0)
    {
        sv_aes_img_demo();
        return 0;
    }

    if (argc >= 3 && strcmp(argv[1], "parse") == 0)
    {
        sv_uint32_t addr = (sv_uint32_t)strtoul(argv[2], NULL, 0);
        sv_aes_img_parse(addr);
        return 0;
    }

    if (argc >= 2 && strcmp(argv[1], "boot") == 0)
    {
        sv_uint32_t real_jump = 0;
        if (argc >= 3)
            real_jump = (sv_uint32_t)strtoul(argv[2], NULL, 0);
        sv_aes_img_boot_app(real_jump);
        return 0;
    }

    SV_LOG_INFO("usage:");
    SV_LOG_INFO("  aes_img demo                - self-contained AES decrypt chain verify");
    SV_LOG_INFO("  aes_img parse <phys_addr>   - parse encrypted app image at phys_addr (hex)");
    SV_LOG_INFO("  aes_img boot [real_jump]    - stage-2 bootloader boot app flow (0=demo,1=real jump)");
    return 0;
}
MSH_CMD_EXPORT(cmd_aes_img, parse/decrypt encrypted app image (demo | parse <phys_addr>));
#endif
