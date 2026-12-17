#include "boot_kvdb.h"
#include "shell.h"

#include <string.h>

/* Keep diagnostics separate from boot policy and image confirmation keys. */
static int shell_kvdb(int argc, char * argv[])
{
    static const char key[] = "diag.probe";
    static const char marker[] = "EtherKit";
    Shell * shell = shellGetCurrent();
    drv_status_t status;

    if ((2 == argc) && (0 == strcmp(argv[1], "write")))
    {
        status = boot_kvdb_write(key, marker, sizeof(marker));
    }
    else if ((2 == argc) && (0 == strcmp(argv[1], "read")))
    {
        char value[sizeof(marker)];
        status = boot_kvdb_read(key, value, sizeof(value));
        if (DRV_OK == status)
        {
            shellWriteString(shell, (0 == memcmp(value, marker, sizeof(marker))) ?
                             "KVDB probe verified\r\n" : "KVDB probe mismatch\r\n");
            return 0;
        }
        if (DRV_ERR == status)
        {
            shellWriteString(shell, "KVDB probe missing or invalid\r\n");
            return 0;
        }
    }
    else if ((2 == argc) && (0 == strcmp(argv[1], "delete")))
    {
        status = boot_kvdb_delete(key);
    }
    else
    {
        shellWriteString(shell, "Usage: kvdb write|read|delete\r\n");
        return 0;
    }

    shellWriteString(shell, (DRV_OK == status) ? "KVDB OK\r\n" : "KVDB operation failed\r\n");
    return 0;
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) |
                 SHELL_CMD_DISABLE_RETURN,
                 kvdb, shell_kvdb, write read or delete the Boot KVDB probe);
