/**
 * @file sv_server_wifi.c
 * @brief WiFi 服务层实现 (状态机 + 事件队列 + TCP 数据通道 + 收帧槽)
 * @date 2026-10-10
 * @note 依赖: RT_USING_WIFI + RT_USING_LWIP (socket 走 lwIP, 与 ble_user_trans.c 同源)
 *       本层职责:
 *         1) 链路 —— 调 BSP 完成初始化/连接, 订阅 BSP 事件进队列供 App 读取
 *         2) 数据 —— 内网就绪后主动建立 TCP 客户端通道, 收流写入帧槽
 *         3) 状态 —— IDLE→CONNECTING→CONNECTED→NETIF_READY→TCP_CONNECTED→STREAMING
 *       lwIP 只提供 socket 语义; 以太网帧以下的 SDIO 传输/驱动/协议均在第三方库内
 */

/* ======================================================================
 * 包含头文件 (Include Headers)
 * ====================================================================== */
#include "sv_server_wifi.h"
#include "sv_bsp_wifi.h"
#include "sv_os.h"
#include "common_typedefs.h"
#include "common_log.h"

#include <string.h>

/*
 * 网络协议栈总开关: 未使能 RT_USING_LWIP 时, 本文件退化为编译期存根,
 * 工程照常构建; 启用 WiFi 只需在工程配置打开相关开关, 本文件无需改动。
 */
#ifdef RT_USING_LWIP
#include <lwip/sockets.h>
#include <lwip/netdb.h>
#include <lwip/inet.h>
#include <lwip/errno.h>

/* ======================================================================
 * 私有宏定义 (Private Macro Definitions)
 * ====================================================================== */

/** @brief 单帧槽三态: 空闲 / 待取 / 使用中 */
#define SV_WIFI_SLOT_IDLE      0U
#define SV_WIFI_SLOT_READY     1U
#define SV_WIFI_SLOT_USING     2U

/** @brief 收流线程退出等待上限 (次数 × 10ms) */
#define SV_WIFI_RECV_EXIT_WAIT_CNT  20U

/** @brief TCP 发送部分写入的最大重试次数 (每次 1ms) */
#define SV_WIFI_SEND_RETRY_MAX      1000U

/* ======================================================================
 * 私有类型定义 (Private Type Definitions)
 * ====================================================================== */

/**
 * @brief 显示帧槽
 */
typedef struct {
    sv_uint8_t  state;      /* SV_WIFI_SLOT_xxx           */
    sv_uint32_t len;        /* 本帧有效字节数             */
    sv_uint8_t *buf;        /* 帧数据地址 (指向帧池)      */
} s_wifi_slot_t;

/**
 * @brief WiFi 服务层运行上下文
 */
typedef struct {
    sv_bool_t                     is_inited;        /* 服务层已初始化            */
    sv_bool_t                     want_streaming;   /* App 已请求投屏 (start)    */
    sv_bool_t                     sm_running;       /* 状态机线程运行标志        */
    sv_bool_t                     sm_exited;        /* 状态机线程已退出          */
    sv_bool_t                     recv_running;     /* 收流线程运行标志          */
    sv_bool_t                     recv_exited;      /* 收流线程已退出            */
    sv_wifi_state_t               state;            /* 当前状态机状态            */
    sv_server_wifi_default_cfg_t  cfg;              /* 生效配置 (init 时拷贝)    */
    sv_thread_t                   sm_task;          /* 状态机线程                */
    sv_thread_t                   recv_task;        /* 收流线程                  */
    sv_queue_t                    event_queue;      /* 事件队列 (App 读取)       */
    sv_mutex_t                    lock;             /* 保护 sock_fd 与帧槽状态   */
    sv_int32_t                    sock_fd;          /* TCP 连接句柄(AP=accepted fd), <0 未建立 */
    sv_int32_t                    listen_fd;        /* TCP 服务端监听句柄(AP 模式), <0 未创建 */
    sv_uint32_t                   frame_max;        /* 单帧槽容量 (字节)         */
    sv_uint8_t                   *frame_pool;       /* 帧池: slot_num × frame_max */
    s_wifi_slot_t                 slots[SV_SERVER_WIFI_FRAME_SLOT_NUM];
    sv_uint32_t                   drop_count;       /* 帧槽全忙而丢弃的次数      */
    sv_uint8_t                    recv_buf[SV_SERVER_WIFI_RECV_BUF_SIZE];
} s_server_wifi_var_t;

/* ======================================================================
 * 私有变量 (Private Variables)
 * ====================================================================== */

/** @brief WiFi 服务层运行上下文 */
static s_server_wifi_var_t s_wifi_var;

/* ======================================================================
 * 私有函数声明 (Private Function Declarations)
 * ====================================================================== */

static void        s_wifi_push_event(sv_wifi_event_type_t type, const sv_wifi_event_info_t *info);
static void        s_wifi_bsp_event_handler(sv_wifi_event_t *event);
static void        s_wifi_sm_tick(void);
static void        s_wifi_sm_entry(void *arg);
static void        s_wifi_recv_entry(void *arg);
static sv_int32_t  s_wifi_tcp_listen(void);
static sv_int32_t  s_wifi_tcp_accept(sv_int32_t listen_fd);
static void        s_wifi_tcp_teardown(void);
static void        s_wifi_frame_store(const sv_uint8_t *data, sv_uint32_t len);

/* ======================================================================
 * 私有函数实现 (Private Function Implementations)
 * ====================================================================== */

/**
 * @brief 投递一条事件到队列供 App 读取
 * @note  队列满时丢弃并计数, 不阻塞调用方 (回调上下文可能来自 SDK 线程)
 */
static void s_wifi_push_event(sv_wifi_event_type_t type, const sv_wifi_event_info_t *info)
{
    sv_wifi_event_msg_t msg;

    (void)memset(&msg, 0, sizeof(msg));
    msg.event = type;
    if (info != SV_NULL) {
        msg.info = *info;
    }

    if (s_wifi_var.event_queue.handle == SV_OS_NULL) {
        return;
    }
    (void)sv_queue_send(s_wifi_var.event_queue, &msg, sizeof(msg));
}

/**
 * @brief BSP 事件回调: 同步本地状态机 + 事件入队 (在 BSP 上下文中执行, 只做轻量工作)
 */
static void s_wifi_bsp_event_handler(sv_wifi_event_t *event)
{
    if ((event == SV_NULL) || (s_wifi_var.is_inited == SV_FALSE)) {
        return;
    }

    switch (event->event) {
    case SV_WIFI_EVENT_GOT_IP:                  /* 网卡就绪(STA=拿到IP / AP=AP_START), 可建 TCP 通道 */
        s_wifi_var.state = SV_WIFI_STATE_NETIF_READY;
        break;
    case SV_WIFI_EVENT_CONNECTED:
        /* STA: AP 连上; AP: 投屏端关联进热点。两者都不应回退已建立的 TCP 状态 */
        if (s_wifi_var.cfg.role == SV_WIFI_ROLE_STA) {
            s_wifi_var.state = SV_WIFI_STATE_CONNECTED;
        }
        break;
    case SV_WIFI_EVENT_DISCONNECTED:
        /* STA: 链路断开, 回 IDLE; AP: 单个投屏端离开, 热点仍在, 状态由 TCP 收流线程管理 */
        if (s_wifi_var.cfg.role == SV_WIFI_ROLE_STA) {
            s_wifi_var.state = SV_WIFI_STATE_IDLE;
        }
        break;
    default:
        break;
    }

    s_wifi_push_event(event->event, &event->info);
}

/**
 * @brief 创建 TCP 服务端监听套接字 (AP 模式: 设备做 server, 投屏端连入推流)
 * @return >=0 监听句柄; <0 失败
 * @note  绑定 INADDR_ANY:server_port, 非阻塞 accept 交给收流线程执行,
 *        避免阻塞状态机线程; 仅 SoftAP 角色使用
 */
static sv_int32_t s_wifi_tcp_listen(void)
{
    struct sockaddr_in addr;
    sv_int32_t         fd;
    sv_int32_t         reuse = 1;

    (void)memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(s_wifi_var.cfg.server_port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    fd = (sv_int32_t)socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        SV_LOG_INFO("[WIFI] listen socket create fail (%d)\r\n", (int)fd);
        return -1;
    }

    (void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        SV_LOG_INFO("[WIFI] bind :%u fail (errno=%d)\r\n",
                    (unsigned int)s_wifi_var.cfg.server_port, (int)errno);
        (void)close(fd);
        return -1;
    }
    if (listen(fd, 1) < 0) {
        SV_LOG_INFO("[WIFI] listen fail (errno=%d)\r\n", (int)errno);
        (void)close(fd);
        return -1;
    }

    SV_LOG_INFO("[WIFI] tcp listening :%u (gw=%s)\r\n",
                (unsigned int)s_wifi_var.cfg.server_port,
                (const char *)s_wifi_var.cfg.server_ip);
    return fd;
}

/**
 * @brief 等待投屏端连入 (阻塞 accept, 由收流线程调用)
 * @param[in] listen_fd 监听句柄
 * @return >=0 已连接句柄; <0 失败/中止
 * @note  teardown 会 shutdown(listen_fd) 唤醒阻塞的 accept
 */
static sv_int32_t s_wifi_tcp_accept(sv_int32_t listen_fd)
{
    sv_int32_t         fd;
    struct sockaddr_in peer;
    socklen_t          peer_len = sizeof(peer);
    sv_int32_t         nodelay = 1;

    fd = (sv_int32_t)accept(listen_fd, (struct sockaddr *)&peer, &peer_len);
    if (fd < 0) {
        return -1;
    }
    (void)setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));
    SV_LOG_INFO("[WIFI] peer connected from %s:%u\r\n",
                inet_ntoa(peer.sin_addr), (unsigned int)ntohs(peer.sin_port));
    return fd;
}

/**
 * @brief 拆除 TCP 通道 (含收流线程回收)
 * @note  仅由状态机线程 / deinit 调用; 收流线程内绝不调用本函数 (避免自删除)
 */
static void s_wifi_tcp_teardown(void)
{
    sv_int32_t fd;
    sv_int32_t lfd;
    sv_uint32_t i;

    fd  = s_wifi_var.sock_fd;
    lfd = s_wifi_var.listen_fd;
    s_wifi_var.sock_fd   = -1;                  /* 先摘句柄, 收流线程据此退出 */
    s_wifi_var.listen_fd = -1;

    if (s_wifi_var.recv_task.handle != SV_OS_NULL) {
        s_wifi_var.recv_running = SV_FALSE;
        /* 同时唤醒阻塞在 accept() 和 recv() 的收流线程 */
        if (lfd >= 0) {
            (void)shutdown(lfd, SHUT_RDWR);
        }
        if (fd >= 0) {
            (void)shutdown(fd, SHUT_RDWR);
        }
        for (i = 0U; (i < SV_WIFI_RECV_EXIT_WAIT_CNT) && (s_wifi_var.recv_exited == SV_FALSE); i++) {
            sv_os_delay_ms(10U);
        }
        (void)sv_thread_delete(s_wifi_var.recv_task);
        s_wifi_var.recv_task.handle = SV_OS_NULL;
    }

    if (fd >= 0) {
        (void)close(fd);
    }
    if (lfd >= 0) {
        (void)close(lfd);
    }
}

/**
 * @brief 把一段收到的数据写入空闲帧槽并通知 App 取用
 * @note  当前为"一次 recv = 一帧"直通; 待投屏帧协议(帧头/长度/类型)确认后,
 *        应在此处改为按帧头切分与类型判定
 */
static void s_wifi_frame_store(const sv_uint8_t *data, sv_uint32_t len)
{
    sv_wifi_event_info_t info;
    sv_uint32_t          i;

    if ((data == SV_NULL) || (len == 0U)) {
        return;
    }

    for (i = 0U; i < SV_SERVER_WIFI_FRAME_SLOT_NUM; i++) {
        s_wifi_slot_t *slot = &s_wifi_var.slots[i];

        if ((slot->state != SV_WIFI_SLOT_IDLE) || (slot->buf == SV_NULL)) {
            continue;
        }
        if (len > s_wifi_var.frame_max) {
            len = s_wifi_var.frame_max;         /* 超长截断, 保护槽容量 */
        }

        (void)memcpy(slot->buf, data, len);
        slot->len = len;

        /* 先写完数据再置 READY, 消费者看到 READY 时数据一定可见 */
        (void)sv_mutex_take(s_wifi_var.lock);
        slot->state = SV_WIFI_SLOT_READY;
        (void)sv_mutex_release(s_wifi_var.lock);

        (void)memset(&info, 0, sizeof(info));
        info.data.data = SV_NULL;               /* 数据由 get_frame 取, 此处只报有新帧 */
        info.data.len  = len;
        s_wifi_push_event(SV_WIFI_EVENT_DATA_RECEIVED, &info);
        return;
    }

    s_wifi_var.drop_count++;                    /* 帧槽全忙: 丢帧不阻塞收流 */
}

/**
 * @brief 状态机单轮推进: 回收收流线程 / 按需建立或拆除 TCP 通道
 * @note  仅由状态机线程调用, TCP 生命周期因此天然串行;
 *        stop/deinit 只改标志位, 不直接拆链, 避免与线程并发操作同一套接字
 */
static void s_wifi_sm_tick(void)
{
    sv_int32_t fd;

    /* 1) 收流线程已退出 -> 回收线程句柄与套接字, 状态回落到内网就绪等待重连 */
    if ((s_wifi_var.recv_task.handle != SV_OS_NULL) &&
        (s_wifi_var.recv_exited != SV_FALSE)) {
        sv_int32_t lfd;
        (void)sv_mutex_take(s_wifi_var.lock);
        fd  = s_wifi_var.sock_fd;
        lfd = s_wifi_var.listen_fd;
        s_wifi_var.sock_fd   = -1;
        s_wifi_var.listen_fd = -1;
        (void)sv_mutex_release(s_wifi_var.lock);
        if (fd >= 0) {
            (void)close(fd);
        }
        if (lfd >= 0) {
            (void)close(lfd);                   /* 关闭监听, 允许下一轮重建 */
        }
        (void)sv_thread_delete(s_wifi_var.recv_task);
        s_wifi_var.recv_task.handle = SV_OS_NULL;
        if (s_wifi_var.state >= SV_WIFI_STATE_TCP_CONNECTED) {
            s_wifi_var.state = SV_WIFI_STATE_NETIF_READY;
        }
        s_wifi_push_event(SV_WIFI_EVENT_TCP_CLOSED, SV_NULL);
    }

    /* 2) App 已停止投屏 -> 拆除 TCP 通道 */
    if ((s_wifi_var.want_streaming == SV_FALSE) && (s_wifi_var.sock_fd >= 0)) {
        s_wifi_tcp_teardown();
        if (s_wifi_var.state >= SV_WIFI_STATE_TCP_CONNECTED) {
            s_wifi_var.state = SV_WIFI_STATE_CONNECTED;
        }
        s_wifi_push_event(SV_WIFI_EVENT_TCP_CLOSED, SV_NULL);
    }

    /* 3) 内网就绪且请求投屏 -> 创建 TCP 监听并启动收流线程(线程内阻塞 accept) */
    if ((s_wifi_var.want_streaming != SV_FALSE) &&
        (s_wifi_var.state == SV_WIFI_STATE_NETIF_READY) &&
        (s_wifi_var.listen_fd < 0) &&
        (s_wifi_var.sock_fd < 0) &&
        (s_wifi_var.recv_task.handle == SV_OS_NULL)) {
        fd = s_wifi_tcp_listen();
        if (fd >= 0) {
            sv_thread_cfg_t t_cfg;

            (void)sv_mutex_take(s_wifi_var.lock);
            s_wifi_var.listen_fd = fd;
            (void)sv_mutex_release(s_wifi_var.lock);

            s_wifi_var.recv_exited  = SV_FALSE;
            s_wifi_var.recv_running = SV_TRUE;
            (void)memset(&t_cfg, 0, sizeof(t_cfg));
            t_cfg.name       = "wifiRx";
            t_cfg.entry      = s_wifi_recv_entry;
            t_cfg.arg        = SV_NULL;
            t_cfg.stack_size = SV_SERVER_WIFI_RECV_TASK_STACK_SIZE;
            t_cfg.priority   = SV_SERVER_WIFI_TASK_PRIORITY;
            s_wifi_var.recv_task = sv_thread_create(&t_cfg);
            if (s_wifi_var.recv_task.handle == SV_OS_NULL) {
                SV_LOG_INFO("[WIFI] recv thread create fail\r\n");
                s_wifi_tcp_teardown();
                s_wifi_var.state = SV_WIFI_STATE_NETIF_READY;
                s_wifi_push_event(SV_WIFI_EVENT_TCP_CLOSED, SV_NULL);
            } else {
                (void)sv_thread_startup(s_wifi_var.recv_task);
                /* 监听已就绪, 等待收流线程 accept 到投屏端后置 TCP_CONNECTED */
                s_wifi_var.state = SV_WIFI_STATE_TCP_CONNECTED;
            }
        }
    }
}

/**
 * @brief 状态机线程: 周期推进状态
 * @note  循环内必须带延时兜底, 避免空转占满 CPU
 */
static void s_wifi_sm_entry(void *arg)
{
    (void)arg;

    SV_LOG_INFO("[WIFI] sm thread start\r\n");

    while (s_wifi_var.sm_running != SV_FALSE) {
        s_wifi_sm_tick();
        sv_os_delay_ms(SV_SERVER_WIFI_POLL_INTERVAL_MS);
    }

    s_wifi_var.sm_exited = SV_TRUE;             /* 已退出: 后续 TCP 回收交给 deinit */
    SV_LOG_INFO("[WIFI] sm thread exit\r\n");
}

/**
 * @brief 收流线程: recv 数据写入帧槽; 任何异常只置退出标志, 由状态机线程回收
 * @note  绝不调用 close()/teardown (避免自删除与死锁)
 */
static void s_wifi_recv_entry(void *arg)
{
    sv_int32_t lfd;
    sv_int32_t fd;

    (void)arg;

    SV_LOG_INFO("[WIFI] recv thread start (waiting peer)\r\n");

    /* 1) 阻塞等待投屏端连入; teardown 会 shutdown(listen_fd) 唤醒本 accept */
    lfd = s_wifi_var.listen_fd;
    if (lfd < 0) {
        s_wifi_var.recv_exited = SV_TRUE;
        return;
    }
    fd = s_wifi_tcp_accept(lfd);
    if ((fd < 0) || (s_wifi_var.recv_running == SV_FALSE)) {
        SV_LOG_INFO("[WIFI] accept aborted\r\n");
        s_wifi_var.recv_exited = SV_TRUE;
        return;
    }

    (void)sv_mutex_take(s_wifi_var.lock);
    s_wifi_var.sock_fd = fd;
    (void)sv_mutex_release(s_wifi_var.lock);
    s_wifi_var.state = SV_WIFI_STATE_STREAMING;
    s_wifi_push_event(SV_WIFI_EVENT_TCP_CONNECTED, SV_NULL);

    /* 2) 已连接: 收流写入帧槽 */
    while (s_wifi_var.recv_running != SV_FALSE) {
        sv_int32_t ret;

        ret = (sv_int32_t)recv(fd, s_wifi_var.recv_buf, SV_SERVER_WIFI_RECV_BUF_SIZE, 0);
        if (ret > 0) {
            s_wifi_frame_store(s_wifi_var.recv_buf, (sv_uint32_t)ret);
        } else if (ret == 0) {
            SV_LOG_INFO("[WIFI] tcp closed by peer\r\n");
            break;
        } else if ((errno == EAGAIN) || (errno == EWOULDBLOCK)) {
            sv_os_delay_ms(1U);                 /* 非阻塞无数据: 延时兜底 */
        } else {
            SV_LOG_INFO("[WIFI] tcp recv err (errno=%d)\r\n", (int)errno);
            break;
        }
    }

    s_wifi_var.recv_exited = SV_TRUE;           /* 交给状态机线程回收 */
    SV_LOG_INFO("[WIFI] recv thread exit (drop=%u)\r\n", (unsigned int)s_wifi_var.drop_count);
}

/* ======================================================================
 * 公共函数实现 (Public Function Implementations)
 * ====================================================================== */

const sv_server_wifi_default_cfg_t *sv_server_wifi_get_default_cfg(void)
{
    static sv_server_wifi_default_cfg_t cfg;
    const sv_bsp_wifi_default_cfg_t   *bsp_cfg = sv_bsp_wifi_get_default_cfg();

    if (bsp_cfg == SV_NULL) {
        return SV_NULL;
    }

    /* 从 BSP 板级默认值映射到 Server 层结构体 (类型完全解耦) */
    (void)memset(&cfg, 0, sizeof(cfg));
    cfg.role        = bsp_cfg->role;
    cfg.server_port = bsp_cfg->server_port;
    (void)memcpy(cfg.ssid, bsp_cfg->ssid, sizeof(cfg.ssid));
    (void)memcpy(cfg.password, bsp_cfg->password, sizeof(cfg.password));
    (void)memcpy(cfg.server_ip, bsp_cfg->server_ip, sizeof(cfg.server_ip));

    return &cfg;
}

sv_wifi_err_t sv_server_wifi_init(const sv_server_wifi_default_cfg_t *cfg)
{
    const sv_bsp_wifi_default_cfg_t *bsp_def;
    sv_bsp_wifi_default_cfg_t        bsp_cfg;
    sv_thread_cfg_t                  t_cfg;
    sv_queue_cfg_t                   q_cfg;
    sv_mutex_cfg_t                   m_cfg;

    if (cfg == SV_NULL) {
        return SV_WIFI_ERROR_PARAM;
    }
    if (s_wifi_var.is_inited != SV_FALSE) {
        return SV_WIFI_OK;                      /* 幂等 */
    }

    (void)memset(&s_wifi_var, 0, sizeof(s_wifi_var));
    s_wifi_var.sock_fd   = -1;                  /* 0 是合法 fd, 显式置 -1 */
    s_wifi_var.listen_fd = -1;
    s_wifi_var.cfg       = *cfg;
    s_wifi_var.state     = SV_WIFI_STATE_IDLE;

    /* 1) 事件队列 (App 通过 read_msg 读取) */
    (void)memset(&q_cfg, 0, sizeof(q_cfg));
    q_cfg.name     = "wifiEvtQ";
    q_cfg.msg_size = (sv_uint32_t)sizeof(sv_wifi_event_msg_t);
    q_cfg.max_msgs = SV_SERVER_WIFI_EVENT_QUEUE_MAX_MSGS;
    s_wifi_var.event_queue = sv_queue_create(&q_cfg);
    if (s_wifi_var.event_queue.handle == SV_OS_NULL) {
        SV_LOG_INFO("[WIFI] event queue create fail\r\n");
        return SV_WIFI_ERROR_NO_MEMORY;
    }

    /* 2) 互斥锁 (保护 sock_fd 与帧槽状态) */
    (void)memset(&m_cfg, 0, sizeof(m_cfg));
    m_cfg.name = "wifiLock";
    s_wifi_var.lock = sv_mutex_create(&m_cfg);
    if (s_wifi_var.lock.handle == SV_OS_NULL) {
        SV_LOG_INFO("[WIFI] mutex create fail\r\n");
        (void)sv_queue_delete(s_wifi_var.event_queue);
        s_wifi_var.event_queue.handle = SV_OS_NULL;
        return SV_WIFI_ERROR_NO_MEMORY;
    }

    /* 3) 帧池 (slot_num × frame_max, 动态分配避免大块 BSS) */
    bsp_def = sv_bsp_wifi_get_default_cfg();
    s_wifi_var.frame_max = ((bsp_def != SV_NULL) && (bsp_def->frame_max != 0U)) ?
                           bsp_def->frame_max : SV_WIFI_FRAME_MAX;
    s_wifi_var.frame_pool = (sv_uint8_t *)sv_malloc(s_wifi_var.frame_max *
                                                    SV_SERVER_WIFI_FRAME_SLOT_NUM);
    if (s_wifi_var.frame_pool == SV_NULL) {
        SV_LOG_INFO("[WIFI] frame pool alloc fail (%u bytes)\r\n",
                    (unsigned int)(s_wifi_var.frame_max * SV_SERVER_WIFI_FRAME_SLOT_NUM));
        (void)sv_mutex_delete(s_wifi_var.lock);
        s_wifi_var.lock.handle = SV_OS_NULL;
        (void)sv_queue_delete(s_wifi_var.event_queue);
        s_wifi_var.event_queue.handle = SV_OS_NULL;
        return SV_WIFI_ERROR_NO_MEMORY;
    }
    {
        sv_uint32_t i;
        for (i = 0U; i < SV_SERVER_WIFI_FRAME_SLOT_NUM; i++) {
            s_wifi_var.slots[i].state = SV_WIFI_SLOT_IDLE;
            s_wifi_var.slots[i].len   = 0U;
            s_wifi_var.slots[i].buf   = s_wifi_var.frame_pool + (i * s_wifi_var.frame_max);
        }
    }

    /* 4) 先登记 BSP 事件回调, 再启动 BSP (避免漏掉初始化期事件) */
    sv_bsp_wifi_event_callback(s_wifi_bsp_event_handler);

    (void)memset(&bsp_cfg, 0, sizeof(bsp_cfg));
    if (bsp_def != SV_NULL) {
        bsp_cfg = *bsp_def;                     /* 保留板级默认(帧上限/信道等) */
    }
    bsp_cfg.role        = cfg->role;            /* 上层可覆盖的角色与链路参数 */
    bsp_cfg.server_port = cfg->server_port;
    (void)memcpy(bsp_cfg.ssid, cfg->ssid, sizeof(bsp_cfg.ssid));
    (void)memcpy(bsp_cfg.password, cfg->password, sizeof(bsp_cfg.password));
    (void)memcpy(bsp_cfg.server_ip, cfg->server_ip, sizeof(bsp_cfg.server_ip));

    if (sv_bsp_wifi_init(&bsp_cfg) != SV_WIFI_OK) {
        SV_LOG_INFO("[WIFI] bsp init fail\r\n");
        goto init_fail;
    }

    /* 5) 状态机线程 */
    s_wifi_var.sm_running = SV_TRUE;
    (void)memset(&t_cfg, 0, sizeof(t_cfg));
    t_cfg.name       = "wifiSm";
    t_cfg.entry      = s_wifi_sm_entry;
    t_cfg.arg        = SV_NULL;
    t_cfg.stack_size = SV_SERVER_WIFI_TASK_STACK_SIZE;
    t_cfg.priority   = SV_SERVER_WIFI_TASK_PRIORITY;
    s_wifi_var.sm_task = sv_thread_create(&t_cfg);
    if (s_wifi_var.sm_task.handle == SV_OS_NULL) {
        SV_LOG_INFO("[WIFI] sm thread create fail\r\n");
        (void)sv_bsp_wifi_deinit();
        goto init_fail;
    }
    (void)sv_thread_startup(s_wifi_var.sm_task);

    s_wifi_var.is_inited = SV_TRUE;
    SV_LOG_INFO("[WIFI] init ok (role=%d, ssid=%s, gw=%s, listen=%u)\r\n",
                (int)cfg->role, (const char *)cfg->ssid,
                (const char *)cfg->server_ip, (unsigned int)cfg->server_port);

    return SV_WIFI_OK;

init_fail:
    sv_bsp_wifi_event_callback(SV_NULL);
    if (s_wifi_var.frame_pool != SV_NULL) {
        sv_free(s_wifi_var.frame_pool);
        s_wifi_var.frame_pool = SV_NULL;
    }
    (void)sv_mutex_delete(s_wifi_var.lock);
    s_wifi_var.lock.handle = SV_OS_NULL;
    (void)sv_queue_delete(s_wifi_var.event_queue);
    s_wifi_var.event_queue.handle = SV_OS_NULL;
    return SV_WIFI_ERROR;
}

sv_wifi_err_t sv_server_wifi_deinit(void)
{
    if (s_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_OK;                      /* 幂等 */
    }

    /* 逆序清理: 停状态机(等其退出) -> 拆 TCP -> 停 BSP -> 释放队列/锁/帧池 */
    s_wifi_var.sm_running     = SV_FALSE;
    s_wifi_var.want_streaming = SV_FALSE;

    if (s_wifi_var.sm_task.handle != SV_OS_NULL) {
        sv_uint32_t i;
        /* 等状态机线程跑完当前一轮自行退出; 之后拆链不再有并发调用者 */
        for (i = 0U; (i < 20U) && (s_wifi_var.sm_exited == SV_FALSE); i++) {
            sv_os_delay_ms(10U);
        }
        (void)sv_thread_delete(s_wifi_var.sm_task);
        s_wifi_var.sm_task.handle = SV_OS_NULL;
    }

    s_wifi_tcp_teardown();                      /* 兜底回收 TCP 与收流线程 */

    (void)sv_bsp_wifi_deinit();
    sv_bsp_wifi_event_callback(SV_NULL);

    if (s_wifi_var.frame_pool != SV_NULL) {
        sv_free(s_wifi_var.frame_pool);
        s_wifi_var.frame_pool = SV_NULL;
    }
    if (s_wifi_var.lock.handle != SV_OS_NULL) {
        (void)sv_mutex_delete(s_wifi_var.lock);
        s_wifi_var.lock.handle = SV_OS_NULL;
    }
    if (s_wifi_var.event_queue.handle != SV_OS_NULL) {
        (void)sv_queue_delete(s_wifi_var.event_queue);
        s_wifi_var.event_queue.handle = SV_OS_NULL;
    }

    (void)memset(&s_wifi_var, 0, sizeof(s_wifi_var));

    SV_LOG_INFO("[WIFI] deinit ok\r\n");

    return SV_WIFI_OK;
}

sv_wifi_err_t sv_server_wifi_start(void)
{
    if (s_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_ERROR_NOT_INIT;
    }

    if (sv_bsp_wifi_start() != SV_WIFI_OK) {
        return SV_WIFI_ERROR;
    }

    /* 允许状态机在内网就绪后自动建 TCP 通道 */
    s_wifi_var.want_streaming = SV_TRUE;
    s_wifi_var.state          = SV_WIFI_STATE_CONNECTING;

    if (sv_bsp_wifi_connect() != SV_WIFI_OK) {
        s_wifi_var.want_streaming = SV_FALSE;
        s_wifi_var.state          = SV_WIFI_STATE_IDLE;
        return SV_WIFI_ERROR_CONNECT_FAILED;
    }

    return SV_WIFI_OK;                          /* 结果由事件异步通知 */
}

sv_wifi_err_t sv_server_wifi_stop(void)
{
    sv_uint32_t i;

    if (s_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_ERROR_NOT_INIT;
    }

    /* TCP 通道由状态机线程统一回收 (不在此处直接拆, 避免与线程并发操作套接字) */
    s_wifi_var.want_streaming = SV_FALSE;
    for (i = 0U; (i < 3U) && (s_wifi_var.sock_fd >= 0); i++) {
        sv_os_delay_ms(SV_SERVER_WIFI_POLL_INTERVAL_MS);
    }

    (void)sv_bsp_wifi_stop();                   /* 内部含 disconnect */
    s_wifi_var.state = SV_WIFI_STATE_IDLE;

    return SV_WIFI_OK;
}

sv_wifi_err_t sv_server_wifi_send(const sv_uint8_t *data, sv_uint32_t len)
{
    sv_uint32_t sent = 0U;
    sv_uint32_t retry = 0U;
    sv_int32_t  fd;

    if (s_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_ERROR_NOT_INIT;
    }
    if ((data == SV_NULL) || (len == 0U)) {
        return SV_WIFI_ERROR_PARAM;
    }

    (void)sv_mutex_take(s_wifi_var.lock);
    fd = s_wifi_var.sock_fd;
    if (fd < 0) {
        (void)sv_mutex_release(s_wifi_var.lock);
        return SV_WIFI_ERROR_DISCONNECTED;
    }

    /* 处理部分写入: 循环补发直至发完 (带重试上限, 避免对端卡死时死循环) */
    while (sent < len) {
        sv_int32_t ret = (sv_int32_t)send(fd, data + sent, len - sent, 0);

        if (ret > 0) {
            sent += (sv_uint32_t)ret;
            retry = 0U;
        } else if ((ret < 0) && ((errno == EAGAIN) || (errno == EWOULDBLOCK)) &&
                   (retry < SV_WIFI_SEND_RETRY_MAX)) {
            retry++;
            sv_os_delay_ms(1U);
        } else {
            SV_LOG_INFO("[WIFI] send fail (sent=%u/%u errno=%d)\r\n",
                        (unsigned int)sent, (unsigned int)len, (int)errno);
            (void)sv_mutex_release(s_wifi_var.lock);
            return SV_WIFI_ERROR_SEND_FAILED;
        }
    }
    (void)sv_mutex_release(s_wifi_var.lock);

    return SV_WIFI_OK;
}

sv_bool_t sv_server_wifi_check_state(void)
{
    return s_wifi_var.is_inited;
}

sv_wifi_state_t sv_server_wifi_get_state(void)
{
    return s_wifi_var.state;
}

sv_err_t sv_server_wifi_read_msg(sv_wifi_event_msg_t *event)
{
    if (event == SV_NULL) {
        return SV_OS_EINVAL;
    }
    if (s_wifi_var.event_queue.handle == SV_OS_NULL) {
        return SV_OS_ERROR;
    }

    return sv_queue_recv(s_wifi_var.event_queue, event, sizeof(sv_wifi_event_msg_t));
}

sv_wifi_err_t sv_server_wifi_get_frame(sv_wifi_frame_t *frame)
{
    sv_uint32_t i;

    if ((frame == SV_NULL) || (s_wifi_var.is_inited == SV_FALSE)) {
        return SV_WIFI_ERROR;
    }

    (void)sv_mutex_take(s_wifi_var.lock);
    for (i = 0U; i < SV_SERVER_WIFI_FRAME_SLOT_NUM; i++) {
        if (s_wifi_var.slots[i].state == SV_WIFI_SLOT_READY) {
            s_wifi_var.slots[i].state = SV_WIFI_SLOT_USING;   /* 取出即置占用 */
            frame->data  = s_wifi_var.slots[i].buf;
            frame->len   = s_wifi_var.slots[i].len;
            frame->type  = SV_WIFI_DATA_JPEG;   /* TODO: 待帧协议确认后按帧头判定 */
            frame->index = i;
            (void)sv_mutex_release(s_wifi_var.lock);
            return SV_WIFI_OK;
        }
    }
    (void)sv_mutex_release(s_wifi_var.lock);

    return SV_WIFI_ERROR;                       /* 暂无新帧 */
}

sv_wifi_err_t sv_server_wifi_release_frame(sv_wifi_frame_t *frame)
{
    if ((frame == SV_NULL) || (frame->index >= SV_SERVER_WIFI_FRAME_SLOT_NUM)) {
        return SV_WIFI_ERROR_PARAM;
    }
    if (s_wifi_var.is_inited == SV_FALSE) {
        return SV_WIFI_ERROR_NOT_INIT;
    }

    (void)sv_mutex_take(s_wifi_var.lock);
    s_wifi_var.slots[frame->index].state = SV_WIFI_SLOT_IDLE;
    s_wifi_var.slots[frame->index].len   = 0U;
    (void)sv_mutex_release(s_wifi_var.lock);

    frame->data = SV_NULL;
    frame->len  = 0U;
    frame->index = 0U;

    return SV_WIFI_OK;
}

#else /* !RT_USING_LWIP */

/* ======================================================================
 * 未使能网络协议栈时的存根实现
 * ======================================================================
 * 供未适配 WiFi 的构建使用: 接口签名保持不变, App 无需条件编译。
 * 需要启用时打开 RT_USING_WIFI / RT_USING_LWIP 等开关即可。
 */

const sv_server_wifi_default_cfg_t *sv_server_wifi_get_default_cfg(void)
{
    static sv_server_wifi_default_cfg_t cfg;
    const sv_bsp_wifi_default_cfg_t   *bsp_cfg = sv_bsp_wifi_get_default_cfg();

    if (bsp_cfg == SV_NULL) {
        return SV_NULL;
    }

    (void)memset(&cfg, 0, sizeof(cfg));
    cfg.role        = bsp_cfg->role;
    cfg.server_port = bsp_cfg->server_port;
    (void)memcpy(cfg.ssid, bsp_cfg->ssid, sizeof(cfg.ssid));
    (void)memcpy(cfg.password, bsp_cfg->password, sizeof(cfg.password));
    (void)memcpy(cfg.server_ip, bsp_cfg->server_ip, sizeof(cfg.server_ip));

    return &cfg;
}

sv_wifi_err_t sv_server_wifi_init(const sv_server_wifi_default_cfg_t *cfg)
{
    (void)cfg;
    SV_LOG_INFO("[WIFI] RT_USING_LWIP not enabled, init skipped\r\n");
    return SV_WIFI_ERROR;
}

sv_wifi_err_t sv_server_wifi_deinit(void)
{
    return SV_WIFI_OK;
}

sv_wifi_err_t sv_server_wifi_start(void)
{
    return SV_WIFI_ERROR_NOT_INIT;
}

sv_wifi_err_t sv_server_wifi_stop(void)
{
    return SV_WIFI_ERROR_NOT_INIT;
}

sv_wifi_err_t sv_server_wifi_send(const sv_uint8_t *data, sv_uint32_t len)
{
    (void)data;
    (void)len;
    return SV_WIFI_ERROR_NOT_INIT;
}

sv_bool_t sv_server_wifi_check_state(void)
{
    return SV_FALSE;
}

sv_wifi_state_t sv_server_wifi_get_state(void)
{
    return SV_WIFI_STATE_IDLE;
}

sv_err_t sv_server_wifi_read_msg(sv_wifi_event_msg_t *event)
{
    (void)event;
    return SV_OS_ERROR;
}

sv_wifi_err_t sv_server_wifi_get_frame(sv_wifi_frame_t *frame)
{
    (void)frame;
    return SV_WIFI_ERROR;
}

sv_wifi_err_t sv_server_wifi_release_frame(sv_wifi_frame_t *frame)
{
    (void)frame;
    return SV_WIFI_ERROR;
}

#endif /* RT_USING_LWIP */
