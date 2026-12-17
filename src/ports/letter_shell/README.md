# EtherKit letter-shell

使用项目内的 `third_party/letter-shell`，裸机主循环调用 `shell_port_poll()`，
命令在前台执行。UART0 使用现有配置：115200 baud、8 数据位、无校验、
1 停止位、无硬件流控。串口终端关闭本地回显，建议使用支持 ANSI 的终端。

启动后显示 letter-shell 欢迎信息和 `etherkit:/$ ` 提示符，无需密码。

| 操作 | 功能 |
| --- | --- |
| `help` / `help echo` | 命令列表 / 指定命令帮助 |
| `cmds` | 命令列表 |
| `clear` | 清屏 |
| `version` | 项目和 shell 版本信息 |
| `echo hello "EtherKit shell"` | 参数解析及回显 |
| Tab | 补全命令；存在多个匹配时列出候选项 |
| 上 / 下方向键 | 浏览最近 5 条历史命令 |
| 左 / 右方向键、Backspace、Delete | 移动光标及编辑输入 |
| CR、LF、CRLF | 提交命令；CRLF 合并为一次回车 |

当前输入行最多 127 个字符，最多 8 个参数（含命令名）。输入行及历史共用
768 字节静态存储。每次轮询最多处理 32 个字符，命令本身同步执行。
基础配置位于 `src/ports/letter_shell/shell_cfg.h`：单实例、非循环任务、
无锁、无动态分配、无文件系统扩展；未接入系统 tick，双击 Tab 快速帮助和
超时锁定不启用。

UART0 中断由驱动内的 user_uart0_callback() 处理。
`src/drivers/uart/drv_uart.c` 提供 2048 字节 RX 环形缓冲（有效容量 2047 字节，
满时丢弃新字节）和带超时的同步 TX 接口，shell 与 MCUboot 串口移植共用它。
TX 使用静态缓冲，超时返回后仍保留数据，直到发送完成后才允许复用。
这两个协议必须分时使用 UART0，进入 MCUboot 串口恢复期间应停止 shell 轮询和
输出。目前主循环默认运行 shell；本次集成未添加恢复模式切换命令。

新增命令可参考 `src/commands/cmd_system.c`：

```c
#include "shell.h"

static int hello(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    shellWriteString(shellGetCurrent(), "hello\r\n");
    return 0;
}

SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) |
                 SHELL_CMD_DISABLE_RETURN,
                 hello, hello, print hello);
```

新增命令源文件时，将文件名加入 src/commands/CMakeLists.txt 的 commands OBJECT 目标。
该目标直接链接进 ELF，避免仅通过命令表引用的对象被静态库归档机制跳过。
上游仅显式编译 shell.c 和 shell_ext.c。
GNU 编译器下，仅对这两个上游源文件添加 `-Wno-conversion`、
`-Wno-sign-conversion` 和 `-Wno-missing-declarations`，抑制旧版本库中的
隐式类型转换及命令/按键处理函数缺少前置声明的告警；其他告警以及
项目移植层、命令和 UART 驱动的严格检查继续保留。
链接脚本 `script/fsp_xspi0_boot.ld` 使用 `KEEP(*(shellCommand))` 保留导出项，
并放在随 `.data` 复制到 RAM 的区域。若重新生成或更换链接脚本，应保留这段设置。

人工验证建议：

1. 构建并烧录，确认上电出现欢迎信息与提示符。
2. 执行 `help`、`help echo`、`version`、`echo hello "EtherKit shell"`。
3. 检查 Tab、上下历史、左右编辑、退格和 Delete。
4. 分别选择 CR、LF、CRLF，确认一条命令仅执行一次。
5. 输入未知命令及超长行，确认提示后仍能继续操作。
