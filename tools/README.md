# SF32LB57 资源打包

在项目根目录运行：

```bash
bash tools/prepare_resources.sh --sdk /Volumes/TB/mac_gitlab_sdk/SiFli-SDK
```

脚本将 EZIP PNG 以 LVGL 8、RGB565、2048 窗口重新转换，生成 `disk/RES` 和
`sv_hmi_project/project/hcpu/build_dpi-hdk_lb57eybbn6_n16_dpi_hcpu/fs_root.bin`。
`img_img_halo_496x496`、`img_ui_37_226x226` 使用 `.ezip`；指针保留 `.bin`。

随后编译：

```bash
cd /Volumes/TB/mac_gitlab_sdk/SiFli-SDK
source ./export.sh
unset SIFLI_SDK_BOARD_SEARCH_PATH
cd /Volumes/TB/sv_x57_project_new/sv_hmi_project/project/hcpu
scons --board=dpi-hdk_lb57eybbn6_n16_dpi_hcpu -j20
```

板级源码继续使用 SDK。项目的 `dpi-hdk_lb57eybbn6_n16_dpi_hcpu/ptab.json`
覆盖分区布局：主程序 4 MiB、FS 9 MiB，FS 地址为 `0x145E0000`，KVDB 地址保持不变。
打包器优先读取项目分区表，无项目覆盖时读取指定 SDK 的板级分区表。
SCons 重新生成 FAT 镜像，并自动将其地址加入 J-Link、串口及 sftool 下载配置。

首次切换此布局时使用完整下载脚本，同时更新固件、FTAB、bootloader 和 FS；
旧文件系统布局不兼容，需要烧录新的资源镜像。脚本本身不执行硬件烧录。
