# RT-EtherKit 开发板 MCU 外设与引脚分配说明

- **参考原理图**：`docs/EtherKit_Board_Schematic.pdf`（RT-EtherKit 以太网开发板，Rev V1.2，2024-12-23）
- **主控 MCU**：Renesas RZ/N2L `R9A07G084M08GBG`（`IC18`，225-pin BGA）
- **电源与 IO 电压域**：
  - 输入电源：`DC IN 9~24V` (`J5`) → `TPS54331` (`IC21`) 降压至 `5V` → PMIC `DA9080` (`IC22`) 产生 `1.1V` / `1.8V` / `3.3V`（上电时序 `1.1V → 1.8V → 3.3V`）
  - IO 电压域：`VCC1833_0 ~ VCC1833_3`（`MDV0 ~ MDV3`）= **1.8V**；`VCC1833_4`（`MDV4`）= **3.3V**

---

## 一、外设总览

| 外设模块 | 硬件芯片 / 接口 | 关键特性说明 | 原理图页 |
| :--- | :--- | :--- | :---: |
| **3 路千兆以太网 / EtherCAT** | 3 × `RTL8211F` (`IC6`/`IC10`/`IC14`) + `HR911130A` (`J2`/`J3`/`J4`) | RGMII 接口（1.8V IO），PHY 地址分别为 `0x01` / `0x02` / `0x03`，共用 MDIO/MDC | Sheet 3–5, 7–8 |
| **QSPI NOR Flash（xSPI0 CS0）** | `GD25LQ64E` (`IC26`, 8MB，4 线 QSPI) | 1.8V IO，片选 `XSPI0_CS0#`（`IC24` DNP 未贴，原理图备注“实际只贴 GD”） | Sheet 8, 10 |
| **HyperRAM（xSPI0 CS1）** | `W958D8NBYA` (`IC23`, 32MB，8 线 HyperBus) | 1.8V IO，片选 `XSPI0_CS1#`，与 Flash 共用 `XSPI0_CKP` 及 `XSPI0_IO0~IO3` | Sheet 8, 10 |
| **EEPROM（I2C）** | `AT24C16` (`IC25`, 16Kbit) | 3.3V，2.2k 上拉，同时引出至 `CN2A` | Sheet 2, 8, 10 |
| **CAN0 / CAN1** | 2 × `TJA1042T/3` (`IC2` / `IC1`) → `CN1` | 120Ω 终端电阻 + `PESD2CAN` 防护；CAN1 与 `CN2A` 复用 | Sheet 1–2, 7 |
| **RS485** | `SP3485` (`IC3`) → `CN1` | 3.3V，120Ω 终端电阻 + `SMBJ6.5CA` 防护，半双工 `DE/RE#` 控制 | Sheet 1, 8 |
| **USB Device** | Type-C 16P (`CN7`) + `BST236A054U` (`IC27`) | USB 2.0 Device，带 `USB_VBUSIN` 检测 | Sheet 6–8, 11 |
| **USB-TTL 调试串口（UART0）** | `CH340N` (`IC28`) → Type-C 16P (`CN8`) | 板载 USB 转串口，连接 MCU `UART0` | Sheet 8, 11 |
| **光耦隔离数字输入 / 输出** | `LTV-247` (`IC4` 输入 / `IC5` 输出) → `CN3` / `CN6` | 4 路隔离输入（`INPUT0~3`）+ 4 路隔离输出（`OUTPUT0~3`） | Sheet 2, 7–8 |
| **ADC（8 通道）** | 2×4P 端子 (`CN5`) + `PESD3V3L1BA` | `AN000~AN003`、`AN100~AN103`，输入范围 **0~1.8V** | Sheet 2, 6 |
| **电机 PWM 与编码器接口** | 扩展排针 `CN2B`（2×20P） | 6 路电机驱动（U/V/W 互补）+ 6 路编码器（A/B/Z 差分） | Sheet 2, 7–8 |
| **通用串口 / SPI / I2C / PMOD** | 扩展排针 `CN2C` & PMOD-SPI (`CN4`) | `SPI3`、`UART4`、`IIC2`，`CN2C` 与 `CN4` 共用引脚 | Sheet 2, 8 |
| **ETH 扩展同步 / 状态 IO** | 扩展排针 `CN2A`（2×20P） | `ETHSW_TDMAOUT0~3`、`ETHSW_PTPOUT0~3`、`ESC_LATCH0/1`、`ETHSW_LP0~2` | Sheet 2, 7–8 |
| **JTAG / SWD 调试接口** | 2×10P 2.54mm IDC (`J1`) | 支持 JTAG 与 SWD | Sheet 2, 6–7 |
| **人机交互（LED / 按键 / 拨码）** | 3 × 用户 LED + 8 × ETH LED + 3 × 按键 + 4 位拨码开关 | 启动模式配置 `SW1`，复位键 `SW2`，用户键 `SW3`/`SW4` | Sheet 7–8, 12 |

---

## 二、外设引脚详细分配

### 1. 系统时钟、复位与启动模式

| MCU 引脚 | BGA 焊球 | 原理图网络名 | 连接目标 / 说明 |
| :--- | :---: | :--- | :--- |
| `EXTCLKIN` | R6 | — | 接 `X4`（25MHz 有源晶振，3.3V）经 33Ω (`R123`) 输入；`XTAL`(R8)/`EXTAL`(R7) 未接 |
| `RES#` | P6 | `RESET#` | 经与门 `IC19`：`Power_PG1` AND (`JTAG_RESET#` / 复位按键 `SW2`) |
| `TRST#` | E2 | `TRST#` | 经与门 `IC20`：`Power_PG1` AND `JTAG_TRST#` |
| `BSCANP` | G2 | `GND` | 直接接地 |
| `MDX` | P5 | `GND` | 直接接地 |
| `P04_5/MD0` | H3 | `MD0` | 启动模式拨码开关 `SW1` Bit 1（10k 上拉至 3.3V） |
| `P04_6/MD1` | H5 | `MD1` | 启动模式拨码开关 `SW1` Bit 2（10k 上拉至 3.3V） |
| `P04_7/MD2` | J1 | `MD2` | 启动模式拨码开关 `SW1` Bit 3（10k 上拉至 3.3V） |
| `P17_0/ESC_IRQ` | F12 | `MDD` | 启动模式拨码开关 `SW1` Bit 4（10k 上拉至 3.3V） |
| `P16_2` | H14 | `NMI` | 标记为 `NMI`（未引出至外部器件） |

---

### 2. 以太网 / EtherCAT（3 路 RGMII）

> 三路 PHY 均为 `RTL8211F`，IO 电平为 1.8V，开启 2ns TXC/RXC 延迟，外部 25MHz 时钟由 MCU `ETHx_REFCLK` 提供（板载无源晶振 `X1`/`X2`/`X3` 均为 DNP 未贴）。

#### 2.1 以太网公共管理与复位信号

| MCU 引脚 | BGA 焊球 | 原理图网络名 | 说明 |
| :--- | :---: | :--- | :--- |
| `P08_7/ETH_MDC` | N5 | `ETH_MDC` | 三路 PHY（ETH0/ETH1/ETH2）共用 MDC |
| `P09_0/ETH_MDIO` | P4 | `ETH_MDIO` | 三路 PHY（ETH0/ETH1/ETH2）共用 MDIO |
| `P13_4/ESC_RESETOUT#` | L12 | `ESC_RESETOUT#` | 三路 PHY 共用复位信号（接各 `RTL8211F` 的 `PHYRSTB`） |
| `P01_0/ETH2_MDIO` | A2 | `ETH0_MDIO` | 经 33Ω 预留至 ETH2（Sheet 5 `R109` 为 DNP，默认未连接） |
| `P01_1/ETH2_MDC` | D3 | `ETH0_MDC` | 经 33Ω 预留至 ETH2（Sheet 5 `R108` 为 DNP，默认未连接） |

#### 2.2 ETH0（`IC6` RTL8211F，PHY 地址 `001` = `0x01`，`J2`）

| MCU 引脚 | BGA 焊球 | 原理图网络名 | 功能 |
| :--- | :---: | :--- | :--- |
| `P09_1/ETH0_REFCLK` | R3 | `ETH0_REFCLK` | 25MHz 参考时钟输出（经 33Ω + 22Ω） |
| `P09_7/ETH0_TXCLK_TXC` | L7 | `ETH0_TXCLK` | RGMII 发送时钟 |
| `P10_0/ETH0_TXEN_TXCTL` | N8 | `ETH0_TXEN` | RGMII 发送控制 |
| `P09_6/ETH0_TXD0` | M7 | `ETH0_TXD0` | RGMII 发送数据 0 |
| `P09_5/ETH0_TXD1` | N7 | `ETH0_TXD1` | RGMII 发送数据 1 |
| `P09_4/ETH0_TXD2` | M6 | `ETH0_TXD2` | RGMII 发送数据 2 |
| `P09_3/ETH0_TXD3` | R4 | `ETH0_TXD3` | RGMII 发送数据 3 |
| `P08_6/ETH0_RXCLK_REF_CLK_RXC` | M5 | `ETH0_RXCLK` | RGMII 接收时钟 |
| `P08_5/ETH0_RXDV_CRSDV_RXCTL` | P3 | `ETH0_RXDV` | RGMII 接收控制 |
| `P10_1/ETH0_RXD0` | M8 | `ETH0_RXD0` | RGMII 接收数据 0 |
| `P10_2/ETH0_RXD1` | L8 | `ETH0_RXD1` | RGMII 接收数据 1 |
| `P10_3/ETH0_RXD2` | L9 | `ETH0_RXD2` | RGMII 接收数据 2 |
| `P08_4/ETH0_RXD3` | N4 | `ETH0_RXD3` | RGMII 接收数据 3 |
| `P10_4/ETH0_LINK` | M9 | `ETH0_LINK` | 链路状态输入（经 3.3V→1.8V 电平转换） |
| `P09_2` | N6 | `ETH0_INT#` | PHY 中断输入（接 `INTB/PMEB`） |

#### 2.3 ETH1（`IC10` RTL8211F，PHY 地址 `010` = `0x02`，`J3`）

| MCU 引脚 | BGA 焊球 | 原理图网络名 | 功能 |
| :--- | :---: | :--- | :--- |
| `P06_1/ETH1_REFCLK` | L3 | `ETH1_REFCLK` | 25MHz 参考时钟输出（经 33Ω + 22Ω） |
| `P06_4/ETH1_TXCLK_TXC` | N1 | `ETH1_TXCLK` | RGMII 发送时钟 |
| `P06_5/ETH1_TXEN_TXCTL` | N2 | `ETH1_TXEN` | RGMII 发送控制 |
| `P06_3/ETH1_TXD0` | K4 | `ETH1_TXD0` | RGMII 发送数据 0 |
| `P06_2/ETH1_TXD1` | M2 | `ETH1_TXD1` | RGMII 发送数据 1 |
| `P05_7/ETH1_TXD2` | M1 | `ETH1_TXD2` | RGMII 发送数据 2 |
| `P06_0/ETH1_TXD3` | L2 | `ETH1_TXD3` | RGMII 发送数据 3 |
| `P07_3/ETH1_RXCLK_REF_CLK_RXC` | M4 | `ETH1_RXCLK` | RGMII 接收时钟 |
| `P07_2/ETH1_RXDV_CRSDV_RXCTL` | P2 | `ETH1_RXDV` | RGMII 接收控制 |
| `P06_6/ETH1_RXD0` | L4 | `ETH1_RXD0` | RGMII 接收数据 0 |
| `P06_7/ETH1_RXD1` | M3 | `ETH1_RXD1` | RGMII 接收数据 1 |
| `P07_0/ETH1_RXD2` | P1 | `ETH1_RXD2` | RGMII 接收数据 2 |
| `P07_1/ETH1_RXD3` | N3 | `ETH1_RXD3` | RGMII 接收数据 3 |
| `P05_5/ETHSW_PHYLINK1` | K2 | `ETH1_LINK` | 链路状态输入（经 3.3V→1.8V 电平转换） |
| `P05_6` | K3 | `ETH1_INT#` | PHY 中断输入（接 `INTB/PMEB`） |

#### 2.4 ETH2（`IC14` RTL8211F，PHY 地址 `011` = `0x03`，`J4`）

| MCU 引脚 | BGA 焊球 | 原理图网络名 | 功能 |
| :--- | :---: | :--- | :--- |
| `P00_3/ETH2_REFCLK` | B3 | `ETH2_REFCLK` | 25MHz 参考时钟输出（经 33Ω + 22Ω） |
| `P00_6/ETH2_TXCLK_TXC` | C3 | `ETH2_TXCLK` | RGMII 发送时钟 |
| `P00_2/ETH2_TXEN_TXCTL` | A3 | `ETH2_TXEN` | RGMII 发送控制 |
| `P01_5/ETH2_TXD0` | B1 | `ETH2_TXD0` | RGMII 发送数据 0 |
| `P01_4/ETH2_TXD1` | E4 | `ETH2_TXD1` | RGMII 发送数据 1 |
| `P01_3/ETH2_TXD2` | C2 | `ETH2_TXD2` | RGMII 发送数据 2 |
| `P01_2/ETH2_TXD3` | B2 | `ETH2_TXD3` | RGMII 发送数据 3 |
| `P24_1/ETH2_RXCLK_REF_CLK_RXC` | B5 | `ETH2_RXCLK` | RGMII 接收时钟 |
| `P00_1/ETH2_RXDV_CRSDV_RXCTL` | D5 | `ETH2_RXDV` | RGMII 接收控制 |
| `P23_7/ETH2_RXD0` | D6 | `ETH2_RXD0` | RGMII 接收数据 0 |
| `P24_0/ETH2_RXD1` | A5 | `ETH2_RXD1` | RGMII 接收数据 1 |
| `P24_2/ETH2_RXD2` | C5 | `ETH2_RXD2` | RGMII 接收数据 2 |
| `P00_0/ETH2_RXD3` | C4 | `ETH2_RXD3` | RGMII 接收数据 3 |
| `P00_5/ETH2_LINK` | B4 | `ETH2_LINK` | 链路状态输入（经 3.3V→1.8V 电平转换） |
| `P00_4` | A4 | `ETH2_INT#` | PHY 中断输入（接 `INTB/PMEB`） |

#### 2.5 以太网 / EtherCAT 状态 LED 与同步扩展 IO（`CN2A` & Sheet 12）

| MCU 引脚 | BGA 焊球 | 原理图网络名 | 连接目标 / 说明 |
| :--- | :---: | :--- | :--- |
| `P20_2/ETH_LED0/ESC_LEDRUN` | D8 | `ETH_LED0` | 绿灯 `D19`（高电平点亮） |
| `P20_3/ETHSW_TDMAOUT2/ETH_LED1/ESC_LEDERR` | D9 | `TDMAOUT2/ETH_LED1` | 红灯 `D20` + `CN2A` Pin 4（复用） |
| `P20_1/ETH_LED2/ESC_LINKACT0` | B9 | `ETH_LED2` | 绿灯 `D21` |
| `P20_4/ETHSW_TDMAOUT3/ETH_LED3/ESC_LINKACT1` | A9 | `TDMAOUT3/ETH_LED3` | 绿灯 `D22` + `CN2A` Pin 6（复用） |
| `P03_0/ETH_LED4` | G3 | `ETH_LED4` | 红灯 `D23` |
| `P22_1/ETH_LED5/ESC_LINKACT2` | A6 | `ETH_LED5` | 绿灯 `D24` |
| `P04_4/ETH_LED6` | H4 | `ETH_LED6` | 红灯 `D25` |
| `P05_0/ETH_LED7` | J5 | `ETH_LED7` | 黄灯 `D27` |
| `P02_2/ETHSW_TDMAOUT0` | F3 | `ETHSW_TDMAOUT0` | `CN2A` Pin 1 |
| `P02_3/ETHSW_TDMAOUT1/CANRX1` | E1 | `ETHSW_TDMAOUT1/CANRX1` | `CN2A` Pin 2（与 `CAN1` 复用） |
| `P01_6/ESC_LATCH0/ESC_LATCH1` | D2 | `ESC_LATCH0/1` | `CN2A` Pin 3 |
| `P13_6/ETHSW_PTPOUT0` | M13 | `ETHSW_PTPOUT0` | `CN2A` Pin 5 |
| `P02_1/ETHSW_PTPOUT1/ESC_SYNC0/ESC_SYNC1` | D1 | `ETHSW_PTPOUT1` | `CN2A` Pin 7 |
| `P05_4/ETHSW_LPI0` | K1 | `ETHSW_LP0` | `CN2A` Pin 8 |
| `P01_7/ETHSW_LPI1` | C1 | `ETHSW_LP1` | `CN2A` Pin 10 |
| `P02_0/ETHSW_LPI2/CANTX1` | E3 | `ETHSW_LP2/CANTX1` | `CN2A` Pin 12（与 `CAN1` 复用） |

---

### 3. xSPI0 外部存储（1.8V）

> QSPI Flash 与 HyperRAM 挂载在同一条 `xSPI0` 总线上，共用 `XSPI0_CKP` 与 `XSPI0_IO0~IO3`，通过 `XSPI0_CS0#` 和 `XSPI0_CS1#` 分别片选。

#### 3.1 QSPI NOR Flash（`IC26` GD25LQ64E，8MB，xSPI0 CS0）

> 原理图备注“实际只贴 GD”，同位兼容封装 `IC24`（`W25Q64JWSSIQ/ZD25WQ32CSIGT`）为 DNP 未贴。

| MCU 引脚 | BGA 焊球 | 原理图网络名 | Flash 引脚 | 备注 |
| :--- | :---: | :--- | :--- | :--- |
| `P15_7/XSPI0_CS0#` | J15 | `XSPI0_CS0#` | `CS` (Pin 1) | 10k 上拉至 1.8V |
| `P14_6/XSPI0_CKP` | K13 | `XSPI0_CKP` | `CLK` (Pin 6) | 与 HyperRAM 共用 |
| `P14_7/XSPI0_IO0` | M15 | `XSPI0_IO0` | `DI(IO0)` (Pin 5) | 与 HyperRAM 共用 |
| `P15_0/XSPI0_IO1` | L11 | `XSPI0_IO1` | `DO(IO1)` (Pin 2) | 与 HyperRAM 共用 |
| `P15_1/XSPI0_IO2` | K14 | `XSPI0_IO2` | `WP(IO2)` (Pin 3) | 与 HyperRAM 共用 |
| `P15_2/XSPI0_IO3` | K15 | `XSPI0_IO3` | `RESET(IO3)` (Pin 7) | 与 HyperRAM 共用 |

#### 3.2 HyperRAM（`IC23` W958D8NBYA，32MB，xSPI0 CS1）

| MCU 引脚 | BGA 焊球 | 原理图网络名 | HyperRAM 引脚 | 备注 |
| :--- | :---: | :--- | :--- | :--- |
| `P16_0/XSPI0_CS1#` | G13 | `XSPI0_CS1#` | `CS#` (A3) | 10k 上拉至 1.8V |
| `P16_1/XSPI0_RESET0#` | H11 | `XSPI0_RESET0#` | `RESET#` (A4) | 10k 上拉至 1.8V |
| `P14_6/XSPI0_CKP` | K13 | `XSPI0_CKP` | `CK` (B2) | 差分时钟正端（与 Flash 共用） |
| `P14_5/XSPI0_CKN` | J12 | `XSPI0_CKN` | `CK#` (B1) | 差分时钟负端 |
| `P14_4/XSPI0_DS` | J13 | `XSPI0_DS` | `RWDS` (C3) | 读写数据选通 |
| `P14_7/XSPI0_IO0` | M15 | `XSPI0_IO0` | `DQ0` (D3) | 与 Flash 共用 |
| `P15_0/XSPI0_IO1` | L11 | `XSPI0_IO1` | `DQ1` (D2) | 与 Flash 共用 |
| `P15_1/XSPI0_IO2` | K14 | `XSPI0_IO2` | `DQ2` (C4) | 与 Flash 共用 |
| `P15_2/XSPI0_IO3` | K15 | `XSPI0_IO3` | `DQ3` (D4) | 与 Flash 共用 |
| `P15_3/XSPI0_IO4` | K11 | `XSPI0_IO4` | `DQ4` (D5) | — |
| `P15_4/XSPI0_IO5` | H13 | `XSPI0_IO5` | `DQ5` (E3) | 带测试点 `TP15` |
| `P15_5/XSPI0_IO6` | J14 | `XSPI0_IO6` | `DQ6` (E2) | — |
| `P15_6/XSPI0_IO7` | H12 | `XSPI0_IO7` | `DQ7` (E1) | — |

---

### 4. 板载 EEPROM（I2C）

| MCU 引脚 | BGA 焊球 | 原理图网络名 | 连接目标 / 说明 |
| :--- | :---: | :--- | :--- |
| `P13_2/ETHSW_PTPOUT2/EEPROM_SCL` | L10 | `EEPROM_SCL` | `AT24C16` (`IC25`) `SCL`（2.2k 上拉至 3.3V）+ `CN2A` Pin 9 |
| `P13_3/ETHSW_PTPOUT3/EEPROM_SDA` | N12 | `EEPROM_SDA` | `AT24C16` (`IC25`) `SDA`（2.2k 上拉至 3.3V）+ `CN2A` Pin 11 |

---

### 5. CAN0 / CAN1 与 RS485（接线端子 `CN1`）

| 外设 | MCU 引脚 | BGA 焊球 | 原理图网络名 | 连接目标 / 说明 |
| :--- | :--- | :---: | :--- | :--- |
| **CAN0** | `P05_3/CANTX0` | J3 | `CANTX0` | `TJA1042T/3` (`IC2`) `TXD` → `CN1` Pin 5/6 |
| **CAN0** | `P05_2/CANRX0` | J4 | `CANRX0` | `TJA1042T/3` (`IC2`) `RXD` |
| **CAN1** | `P02_0/ETHSW_LPI2/CANTX1` | E3 | `ETHSW_LP2/CANTX1` | `TJA1042T/3` (`IC1`) `TXD` → `CN1` Pin 3/4（与 `CN2A` Pin 12 复用） |
| **CAN1** | `P02_3/ETHSW_TDMAOUT1/CANRX1` | E1 | `ETHSW_TDMAOUT1/CANRX1` | `TJA1042T/3` (`IC1`) `RXD`（与 `CN2A` Pin 2 复用） |
| **RS485** | `P21_3/RS485_TXD` | A8 | `RS485_TXD` | `SP3485` (`IC3`) `DI` → `CN1` Pin 1/2 |
| **RS485** | `P21_2/RS485_RXD` | C8 | `RS485_RXD` | `SP3485` (`IC3`) `RO` |
| **RS485** | `P22_0/RS485_DE5` | A7 | `RS485_DE5` | `SP3485` (`IC3`) `DE` & `RE#`（收发方向控制） |

---

### 6. USB Device 与 USB-TTL 串口（UART0）

| 外设 | MCU 引脚 | BGA 焊球 | 原理图网络名 | 连接目标 / 说明 |
| :--- | :--- | :---: | :--- | :--- |
| **USB Device** | `USB_DP` | R13 | `USB_DP` | Type-C `CN7` DP（1.5k 上拉至 3.3V） |
| **USB Device** | `USB_DM` | P13 | `USB_DM` | Type-C `CN7` DN |
| **USB Device** | `USB_RREF` | P15 | — | 接 1.8k (`R125`) 精密电阻至 `USB_GND` |
| **USB Device** | `P07_4/USB_VBUSIN` | R2 | `USB_VBUSIN` | `CN7` VBUS 经 15k/30k 分压检测 |
| **USB Device** | `P17_5/USB_OVRCUR` | F15 | `USB_OVRCUR` | 4.7k (`R154`) 上拉至 3.3V |
| **USB-TTL (UART0)** | `P16_5/UART0_TXD` | H15 | `UART0_TXD` | `CH340N` (`IC28`) `RXD` → Type-C `CN8` |
| **USB-TTL (UART0)** | `P16_6/UART0_RXD` | G11 | `UART0_RXD` | `CH340N` (`IC28`) `TXD` → Type-C `CN8` |

---

### 7. 光耦隔离数字输入 / 输出（`CN3` / `CN6`）

| 方向 | MCU 引脚 | BGA 焊球 | 原理图网络名 | 连接目标 / 说明 |
| :--- | :--- | :---: | :--- | :--- |
| **隔离输入** | `P04_1` | H2 | `INPUT0` | 光耦 `LTV-247` (`IC4`) 通道 1 ← `CN3` Pin 1/2（4.7k 上拉至 3.3V） |
| **隔离输入** | `P16_7` | G14 | `INPUT1` | 光耦 `LTV-247` (`IC4`) 通道 2 ← `CN3` Pin 3/4 |
| **隔离输入** | `P17_3` | F14 | `INPUT2` | 光耦 `LTV-247` (`IC4`) 通道 3 ← `CN3` Pin 5/6 |
| **隔离输入** | `P18_6/SCK4` | C15 | `INPUT3` | 光耦 `LTV-247` (`IC4`) 通道 4 ← `CN3` Pin 7/8 |
| **隔离输出** | `P12_4` | N11 | `OUTPUT0` | 光耦 `LTV-247` (`IC5`) 通道 1 → `CN6` Pin 8/7 |
| **隔离输出** | `P22_3/ETH_LED1` | B6 | `OUTPUT1` | 光耦 `LTV-247` (`IC5`) 通道 2 → `CN6` Pin 6/5 |
| **隔离输出** | `P22_2` | C6 | `OUTPUT2` | 光耦 `LTV-247` (`IC5`) 通道 3 → `CN6` Pin 4/3 |
| **隔离输出** | `P17_4` | F13 | `OUTPUT3` | 光耦 `LTV-247` (`IC5`) 通道 4 → `CN6` Pin 2/1 |

---

### 8. ADC 模拟输入（`CN5`，0~1.8V）

> 参考电压 `VREFH0` (`C11`)、`VREFH1` (`C10`) 均接 1.8V；每路均经 100Ω 限流电阻与 `PESD3V3L1BA` 防护。

| MCU 引脚 | BGA 焊球 | 原理图网络名 | 端子位置 |
| :--- | :---: | :--- | :---: |
| `AN000` | B13 | `AN000` | `CN5` Pin 1 |
| `AN001` | C12 | `AN001` | `CN5` Pin 2 |
| `AN002` | B14 | `AN002` | `CN5` Pin 3 |
| `AN003` | C13 | `AN003` | `CN5` Pin 4 |
| `AN100` | B12 | `AN100` | `CN5` Pin 5 |
| `AN101` | A14 | `AN101` | `CN5` Pin 6 |
| `AN102` | B11 | `AN102` | `CN5` Pin 7 |
| `AN103` | A13 | `AN103` | `CN5` Pin 8 |

---

### 9. 电机控制（Timer / PWM）与编码器扩展接口（`CN2B`）

| 分类 | MCU 引脚 | BGA 焊球 | 排针信号名 | `CN2B` 引脚 | 备注 |
| :--- | :--- | :---: | :--- | :---: | :--- |
| **电机 PWM** | `P03_6` | G4 | `MOTOR_U+` | Pin 17 | — |
| **电机 PWM** | `P03_7` | G5 | `MOTOR_U-` | Pin 18 | — |
| **电机 PWM** | `P05_1` | J2 | `MOTOR_V+` | Pin 19 | — |
| **电机 PWM** | `P21_4` | E7 | `MOTOR_V-` | Pin 20 | — |
| **电机 PWM** | `P03_5` | G1 | `MOTOR_W+` | Pin 21 | — |
| **电机 PWM** | `P04_0` | H1 | `MOTOR_W-` | Pin 22 | — |
| **编码器** | `P21_7` | B7 | `Encoder_A+` | Pin 23 | 100k 上拉至 3.3V (`R151`) |
| **编码器** | `P21_1` | B8 | `Encoder_A-` | Pin 24 | 100k 上拉至 3.3V (`R152`) |
| **编码器** | `P21_5` | C7 | `Encoder_B+` | Pin 25 | 100k 上拉至 3.3V (`R153`) |
| **编码器** | `P21_6` | D7 | `Encoder_B-` | Pin 26 | 100k 上拉至 3.3V (`R150`) |
| **编码器** | `P00_7` | D4 | `Encoder_Z+` | Pin 27 | — |
| **编码器** | `P18_3` | E13 | `Encoder_Z-` | Pin 28 | 100k 上拉至 3.3V (`R149`) |

---

### 10. 通用串行外设扩展（`CN2C` 与 PMOD-SPI `CN4` 共用）

| MCU 引脚 | BGA 焊球 | `CN2C` 功能 / 引脚 | `CN4` (PMOD-SPI) 功能 / 引脚 |
| :--- | :---: | :--- | :--- |
| `P18_1` | D15 | `SS3` (Pin 34) | `SS3` (Pin 1) |
| `P18_0/SPI3_MOSI` | E14 | `SPI3_MOSI` (Pin 35) | `SPI3_MOSI` (Pin 2) |
| `P17_7/SPI3_MISO` | E15 | `SPI3_MISO` (Pin 37) | `SPI3_MISO` (Pin 3) |
| `P17_6/SCK3` | G15 | `SCK3` (Pin 33) | `SCK3` (Pin 4) |
| `P18_4/UART4_TXD` | E12 | `UART4_TXD` (Pin 31) | `INT` (Pin 7) |
| `P18_5/UART4_RXD` | D13 | `UART4_RXD` (Pin 32) | `REST` (Pin 8) |
| `P13_5/IIC_SCL2` | M12 | `IIC_SCL2` (Pin 36) | `IO1` (Pin 9) |
| `P18_2/IIC_SDA2` | D14 | `IIC_SDA2` (Pin 38) | `IO2` (Pin 10) |

---

### 11. JTAG / SWD 调试接口（`J1` 2×10P）

| MCU 引脚 | BGA 焊球 | 原理图网络名 | `J1` 引脚 |
| :--- | :---: | :--- | :---: |
| `TRST#` | E2 | `JTAG_TRST#`（经 `IC20` 与门） | Pin 3 (`NTRST`) |
| `P02_5/JTAG/SWD_TDI` | F2 | `JTAG/SWD_TDI` | Pin 5 (`TDI`) |
| `P02_6/JTAG/SWD_TMS_SWDIO` | F5 | `JTAG/SWD_TMS_SWDIO` | Pin 7 (`TMS`) |
| `P02_7/JTAG/SWD_TCK_SWCLK` | F1 | `JTAG/SWD_TCK_SWCLK` | Pin 9 (`TCK`) |
| `P02_4/JTAG/SWD_TDO` | F4 | `JTAG/SWD_TDO` | Pin 13 (`TDO`) |
| `RES#` | P6 | `JTAG_RESET#`（经 `IC19` 与门） | Pin 15 (`NRST`) |

---

### 12. 用户 LED 与按键（Sheet 12）

| 类型 | MCU 引脚 | BGA 焊球 | 原理图网络名 | 器件与电气特性 |
| :--- | :--- | :---: | :--- | :--- |
| **用户 LED** | `P14_3` | M14 | `LED0` | 红灯 `D26`（接 3.3V，**低电平点亮**） |
| **用户 LED** | `P14_0` | L13 | `LED1` | 蓝灯 `D28`（接 3.3V，**低电平点亮**） |
| **用户 LED** | `P14_1` | L14 | `LED2` | 绿灯 `D29`（接 3.3V，**低电平点亮**） |
| **按键** | `P14_2` | K12 | `KEY1` | `SW3`（10k 上拉至 **1.8V**，按下为低电平） |
| **按键** | `P16_3` | G12 | `KEY2` | `SW4`（10k 上拉至 **1.8V**，按下为低电平） |
| **复位键** | `RES#` | P6 | `SW_RESET#` | `SW2`（10k 上拉至 3.3V，经 `IC19` 触发系统复位） |

---

## 三、未连接（悬空）引脚与硬件注意事项

1. **未使用的 MCU 引脚**：
   - `P13_7` (`M11`)、`P19_0/USB_VBUSEN` (`B15`)、`XTAL` (`R8`)、`EXTAL` (`R7`)
   - `AN104` (`A12`)、`AN105` (`B10`)、`AN106` (`A11`)、`AN107` (`C9`)
2. **引脚复用 / 共用提示**：
   - `P02_0` / `P02_3` 同时连接板载 `CAN1` (`IC1`) 与扩展排针 `CN2A`，使用时二选一。
   - `P13_2` / `P13_3` 同时连接板载 `AT24C16` EEPROM 与扩展排针 `CN2A`。
   - `P20_3` / `P20_4` 同时连接板载以太网状态灯 `D20`/`D22` 与 `CN2A`。
   - `CN2C`（UART4 / SPI3 / IIC2）与 `CN4`（PMOD-SPI）为完全同一组引脚，不能同时插接冲突外设。
3. **电平注意**：
   - ADC 输入电压严禁超过 **1.8V**。
   - `KEY1` (`P14_2`) 和 `KEY2` (`P16_3`) 位于 **1.8V IO 域**，而 `P18_x`、`P21_x`、`P13_x` 等为 **3.3V IO 域**（或按 `MDV0~MDV4` 对应域配置）。
