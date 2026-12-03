# Windows USB 烧录与串口调试

## 准备

1. 安装 ESP-IDF 5.5.4 与 ESP32-C6 工具链。本机脚本会优先加载 `D:\RPA\ESP32\tools\esp-idf-5.5.4`。
2. 使用支持数据传输的 USB 线连接开发板，在设备管理器确认 COM 端口。
3. 日常网关使用 FULL；Stage 5 保留作硬件诊断。Stage 1～4 不再发布。

## 主网关

直接烧录仓库中当前 FULL 预编译固件：

```bat
cd /d D:\RPA\ESP32\projects\esp32lightctl
flash.bat COM9 full
monitor.bat COM9 full
```

重新构建后烧录：

```bat
build-full.bat
flash.bat COM9 full
```

需要 Stage 5 诊断固件时：

```bat
build-stage5.bat
flash.bat COM9 stage5
monitor.bat COM9 stage5
```

普通烧录不会擦除 Wi-Fi、管理账户、定时任务、红外码或 Zigbee 网络数据。

## 专用 Zigbee Router

Router 是 `router/` 下的独立子项目。第一次把备用网关板转换成 Router 时，确认端口后执行：

```bat
router\flash.bat COM8 fresh
router\monitor.bat COM8
```

`fresh` 会清除指定开发板的整个 Flash，严禁对办公室主网关使用。已经入网的 Router 后续升级不要带 `fresh`：

```bat
router\build.bat
router\flash.bat COM8
```

详细流程见 [Zigbee Router 指南](ZIGBEE_ROUTER.md)。

## 固定烧录地址

Stage 5、FULL 与 Router 当前均使用三个文件：

| 地址 | 网关文件 | Router 文件 |
|---:|---|---|
| `0x0000` | `bootloader.bin` | `bootloader.bin` |
| `0x8000` | `partition-table.bin` | `partition-table.bin` |
| `0x10000` | `esp32c6_light_gateway.bin` | `esp32c6_zigbee_router.bin` |

发布文件分别位于 `firmware/stage5`、`firmware/full` 与 `firmware/router`。下载后应使用 `certutil -hashfile <文件> SHA256` 对照 `firmware/SHA256SUMS.txt`。

## 下载模式和串口

如果烧录停在 `Connecting...`：按住 BOOT，短按 RESET，松开 BOOT 后重试。正常运行不需要按住 BOOT，也不应永久短接下载引脚。退出串口监控使用 `Ctrl+]`。

线材或串口不稳定时可把烧录波特率从 460800 降为 115200。COM 端口反复消失通常应先检查数据线、USB 供电和 USB-UART 驱动。

## 破坏性命令警告

以下命令会清除整片 Flash，导致 Wi-Fi、账户、Zigbee 网络、设备映射、定时任务、RF433 和空调红外码全部丢失：

```bat
idf.py -p COM9 erase-flash
```

除明确执行恢复出厂或转换专用 Router 外，不要使用。升级 Zigbee SDK 或分区表前应先读取完整 8 MiB Flash 备份。

## 必须保留的日志

从复位第一行开始保存串口输出，至少应包含固件版本、复位原因、IPv4/mDNS、Wi-Fi 断线 reason、Coordinator/Router 网络状态、设备 announce、端点与 Cluster、控制命令、状态反馈、Heap、任务栈和错误原因。编译日志与实机串口日志应分开归档。
