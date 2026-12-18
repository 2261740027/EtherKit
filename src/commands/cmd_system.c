#include "shell.h"
#include "boot_upgrade.h"

static int shell_upgrade(int argc, char * argv[])
{
    (void) argv;
    if (argc == 1)
    {
        boot_upgrade();
    }
    else
    {
        shellWriteString(shellGetCurrent(), "Usage: upgrade\r\n");
    }
    return 0;
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) |
                 SHELL_CMD_DISABLE_RETURN,
                 upgrade, shell_upgrade, receive a raw BIN into A using YMODEM);

static int shell_version(int argc, char * argv[])
{
    (void) argc;
    (void) argv;
    shellWriteString(shellGetCurrent(), "EtherKit (RZ/N2L)\r\nletter-shell " SHELL_VERSION "\r\n");
    return 0;
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) |
                 SHELL_CMD_DISABLE_RETURN,
                 version, shell_version, show firmware and shell version);

static int shell_echo(int argc, char * argv[])
{
    Shell * shell = shellGetCurrent();
    for (int i = 1; i < argc; i++)
    {
        if (i > 1)
        {
            shellWriteString(shell, " ");
        }

        shellWriteString(shell, argv[i]);
    }

    shellWriteString(shell, "\r\n");
    return 0;
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN) |
                 SHELL_CMD_DISABLE_RETURN,
                 echo, shell_echo, echo arguments);
