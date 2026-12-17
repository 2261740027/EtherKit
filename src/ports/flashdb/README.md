# Boot KVDB

FlashDB 2.2.0 通过随包 FAL 和现有 `drv_flash` 访问 GD25LQ64E。
[分区定义](../../config/flash_layout.h)将末尾 32 KiB（`0x7F8000–0x7FFFFF`）划给
`boot_kvdb`，共 8 个 4 KiB 擦除扇区。扇区头、记录和垃圾回收会占用部分空间。
FAL 只注册这个分区，按 NOR Flash 的 1 bit 状态更新方式配置，驱动仍按字节寻址。

## 使用

链接 `boot_kvdb`，包含 [boot_kvdb.h](boot_kvdb.h)。在第一阶段 Flash 就绪后调用
`boot_kvdb_init()`。挂载可能触发掉电恢复或垃圾回收，第二阶段跳转路径不调用。
所有接口由前台串行使用，不在中断中访问。

- `boot_kvdb_write(key, data, size)` 写入或替换非空二进制记录。键名为 1–63 字节，整条记录含元数据需能放入一个扇区。
- `boot_kvdb_read(key, data, size)` 要求长度完全匹配，仅在返回 `DRV_OK` 时使用结果。
- `boot_kvdb_delete(key)` 删除指定键。I/O 失败后需重新挂载才能继续写入。

## 迁移和人工验证

旧版应用存储上限为 `0x7FFFFF`。升级前将应用工程的上限改为 `0x7F7FFF`，
并迁移末尾 32 KiB 的旧数据。仅当整个分区均为 `0xFF` 时自动建库。
如果旧数据、扇区头损坏或首次建库中断导致挂载失败，终端会提示
`Boot KVDB unavailable` 并继续进入 Shell。先备份并检查该区，确认可重建时
仅擦除这 8 个扇区，再重启。

1. 在测试板上记录 A/B 和应用存储区内容，确保 Boot KVDB 区空白后启动。
2. 执行 `kvdb write`，应返回 `KVDB OK`。断电重启，执行 `kvdb read`，应返回 `KVDB probe verified`。
3. 执行 `kvdb delete` 并重启，再次读取应返回 `KVDB probe missing or invalid`。这些命令仅操作 `diag.probe`。
4. 比较 A/B 和应用存储区内容，应无变化。另用未建库且末字节非空白的测试分区验证启动时保留原数据。
