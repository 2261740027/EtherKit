# 第三方依赖

- MCUboot：Git 子模块，来源见 [.gitmodules](../.gitmodules)，版本由主仓库的
  gitlink 固定。本次迁移沿用 6d1ac64419c178276a14f3f7d1b8f90d0dcdec1f。
  构建清单位于本目录，配置与适配代码位于 src/ports/mcuboot。
- [letter-shell](https://github.com/NevermindZZT/letter-shell) 3.1.2：来自项目提供的发布包。保留
  [MIT 许可证](letter-shell/LICENSE)、shell.c、shell.h、shell_ext.c 和 shell_ext.h；
  核心文件未修改。项目的 shell_cfg.h 位于 src/ports/letter_shell。
  更新时只替换上述核心文件和许可证，避免上游同名配置覆盖项目配置。
