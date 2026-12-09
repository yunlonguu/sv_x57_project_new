# sv_board_57x 资源打包

在已初始化的 SiFli SDK 环境中，从项目根目录运行（PowerShell）：

```powershell
.\tools\prepare_resources.bat --sdk "$env:SIFLI_SDK"
```

脚本把 UI 图片和字体整理为 `disk/RES`，并生成 `sv_hmi_project/project/hcpu/build_sv_board_57x_hcpu/fs_root.bin`。当前工程使用 `sv_hmi_project/project/hcpu/sf32lb57x/ptab.json` 中的 9 MiB 文件系统分区，而不是自定义板目录中的默认分区大小。图片或字体变更后应重新运行资源脚本。

然后从项目根目录编译：

```powershell
$boards = (Resolve-Path .\sv_board).Path
Set-Location .\sv_hmi_project\project\hcpu
scons --board=sv_board_57x --board_search_path="$boards" -j11
```

脚本不烧录硬件。首次切换分区布局时，应使用匹配的固件、FTAB、bootloader 和文件系统镜像。
