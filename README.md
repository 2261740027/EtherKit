# EtherKit Bootloader

Renesas RZ/N2L 裸机工程。首次检出或从旧目录结构切换后，在仓库根目录执行
`git submodule update --init --recursive`，然后重新配置 CMake。

| 目录 | 职责 |
| --- | --- |
| `src/hal_entry.c`、`src/app/` | FSP 入口与 WarmStart；应用初始化及前台轮询 |
| `src/drivers/` | UART0、外部 Flash、系统操作；公共接口使用标准 C 类型 |
| `src/components/` | 单生产者单消费者环形缓冲、Base64、CRC16 |
| `src/ports/` | MCUboot、letter-shell 的适配与专属配置 |
| `src/commands/` | 项目命令，用 SHELL_EXPORT_CMD 导出 |
| `src/config/` | 应用轮询参数、板级参数、Flash 容量及分区 |
| `third_party/` | [第三方依赖及版本](third_party/README.md) |
| `rz/`、`rz_cfg/`、`rz_gen/` | FSP 管理的驱动与生成代码 |

新增源码需显式加入所属模块的 `CMakeLists.txt`。根工程在 RASC 收集源码时排除
`src/`，生成的 CMake 脚本仍负责 FSP 和 ELF。组件不依赖驱动或业务；
驱动可使用组件，适配层连接驱动与第三方接口。告警例外只作用于上游实现。

### 外部 Flash

[分区定义](src/config/flash_layout.h) 使用芯片内字节偏移。8 MiB NOR 的前 512 KiB
为只读 Bootloader，A、B 槽各 1.5 MiB，应用存储为 4576 KiB，末尾 32 KiB 为 Boot KVDB。
`drv_flash_*` 接受芯片偏移，`flash_area_*` 接受分区内偏移。物理驱动检查范围、
保护区和擦除对齐，完成写擦后读回校验。参见 [主机模拟测试](tests/flash_port/README.md)。

### 串口升级设计

[Bootloader 临时方案](docs/EtherKit_Bootloader_Design.md) 通过 UART0 使用 YMODEM
接收裸 `app.bin`，直接覆盖 A 区，只从 A 启动。B 区保留，允许同版重刷和降级。
裸 BIN 首条指令按 Thumb 链接至 `0x10000200`，最大 `0x17FE00` 字节。
首次启动或接收中断后自动等待发送。已有完整应用时，倒计时 3 秒内按小写 `x`
进入 Shell，执行 `upgrade` 再发送文件。传输成功后自动复位。
覆盖期间断电需重新发送，详见[主机测试说明](tests/boot/README.md)。

### UART0 command shell

已集成 letter-shell 3.1.2。UART0 使用 115200、8N1，维护模式进入
`etherkit:/$ ` 命令行，支持 `help`、`cmds`、`clear`、`version`、`echo`，
以及 Tab 补全、历史记录和行编辑。
移植说明、命令扩展方式及人工验证步骤见 [shell README](src/ports/letter_shell/README.md)。

###  Building via CLI:
Check CMakePresets.json file for preset configuration. Define related environment variables or create your own CMakeUserPresets.json file according to your own system. Required variables:

- RASC_EXE_PATH: Path of FSP Smart Configurator
- ARM_GCC_TOOLCHAIN_PATH: Path of toolchain's binary directory
- If ninja is not in the PATH, CMAKE_MAKE_PROGRAM should point to the ninja executable file path

Configure: ```cmake --preset <config preset name>```

- Ex.: ```cmake --preset DebugCI```
- Ex.: ```cmake --preset ReleaseCI```

Build: ```cmake --build --preset <build preset name>```
- Ex.: ```cmake --build --preset Debug```
- Ex.: ```cmake --build --preset Release```

### Configure via Visual Studio Code Presets
- Define related environment variables needed in CMakePresets.json or if Renesas Platform Extension is installed let it create CMakeUserPresets.json for your environment
- Select configure preset and click build in VS Code status bar


### Configure via Visual Studio Code Kits

- Set ARM_GCC_TOOLCHAIN_PATH as an environment variable before starting VS code or alternatively set ARM_GCC_TOOLCHAIN_PATH in .vscode/cmake-kits.json
- Set RASC_EXE_PATH, Path of FSP Smart Configurator
- Select "ARM_GCC_TOOLCHAIN_PATH GCC kit with toolchainFile" kit in VS Code status bar
- It is recommended to avoid spaces in the toolchain and project paths as they might be interpreted as delimiters by CMake and the other build tools.

Example:

```set ARM_GCC_TOOLCHAIN_PATH=/your/toolchain/bin/path```
```set RASC_EXE_PATH=/your/smart/configurator/path```
```cd /your/project/location
```code .```
or alternatively,  ```code  your-code-workspace-file```
- Click build in VS Code status bar

### Switching to CMake Kits on VS Code
- Set "cmake.useCMakePresets" to "never" to enable Kits
- Set "cmake.useCMakePresets" to "always" to enable Presets
- Set "cmake.useCMakePresets" to "auto" to enable Presets when preset json files exist
