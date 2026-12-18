# Boot YMODEM 主机测试

在仓库根目录使用已配置 GCC 的 PowerShell 执行。

```powershell
New-Item -ItemType Directory -Force build
gcc -std=c99 -Wall -Wextra -Werror -O2 -Isrc/app -Isrc/config -Isrc/drivers -Isrc/drivers/uart -Isrc/drivers/system -Isrc/drivers/flash -Isrc/ports/flashdb -Isrc/components/crc16 tests/boot/test_upgrade.c src/app/boot_image.c src/app/boot_receive.c src/components/crc16/crc16.c -o build/test_upgrade.exe
./build/test_upgrade.exe
```

测试使用内存模拟 UART、A 区及 KVDB，执行实际接收和写入逻辑。覆盖 CRC 错误、
包号回绕、重传、混合块大小、跨扇区、末包截断、长度溢出、取消、提前结束、
缺少结束块、Flash 写入失败、记录提交失败和最大文件。
实际断电恢复、复位、串口时序和应用入口见[实板验收用例](../../docs/EtherKit_Bootloader_Design.md)。
