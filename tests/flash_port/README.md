Run the real MCUboot flash port against a host FSP mock (GCC, no board required):

```powershell
gcc -std=c99 -O2 -Wall -Wextra -Werror -Itests/flash_port -Isrc/bootloader/mcuboot_port/include tests/flash_port/test_flash_port.c src/bootloader/mcuboot_port/mcuboot_flash_port.c -o build/test_flash_port.exe
./build/test_flash_port.exe
```

The mock enforces NOR programming rules, FSP transfer alignment, 64-byte limits,
page boundaries and erase alignment. Tests cover initialization retries, borrowed
instances, busy/status/API failures, protected regions, integer overflow,
bootloader protection, partition limits and sector enumeration. Memory-backed
tests do not verify the board's SPI timing, MPU/cache setup or physical flash.
