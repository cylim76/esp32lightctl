# LG 空调红外学习码本地备份

创建日期：2026-11-30（北京时间）

本目录保存从当前 ESP32-C6 的独立 `ir_data` NVS 分区读取并导出的三组红外学习码：

- `off`：明确关机指令，不是 Toggle。
- `cool_on`：学习时遥控器所显示的完整制冷状态。
- `heat_on`：学习时遥控器所显示的完整制热状态。

## 文件用途

- `lg_ac_ir_2026-11-30.json`：可移植备份。包含完整 mark/space 微秒时序、起始电平、配置载波、占空比、协议识别结果、原始结构体和校验信息，适合以后接入小智机器人或其他支持原始红外时序的控制器。
- `lg_ac_ir_2026-11-30_nvs.bin`：ESP32 `ir_data` 分区的 64 KiB 原始镜像，只用于精确恢复或重新解析，不是可直接单独启动的固件。

两个文件均不包含 Wi-Fi 密码、管理员密码、RainMaker 凭据或 Zigbee 网络密钥。

## 重放注意事项

- `durations_us` 从 `mark_level` 指示的 MARK 开始，之后依次交替为 SPACE、MARK、SPACE。
- 当前配置/估计载波为 38 kHz、占空比 33%。普通 38 kHz 解调接收头无法测量实际载波频率，因此 JSON 中没有把 38 kHz 标为实测值。
- 制冷和制热码是完整状态帧，重放时会恢复学习当时的模式、温度和风速，而不是只发送一个抽象“开机”动作。
- 设备已完成 RMT 发射测试并听到空调蜂鸣反馈；空调实际工作状态仍应在解除中央控制后现场确认。

重新从原始分区生成 JSON：

```bat
call D:\RPA\ESP32\tools\esp-idf-5.5.4\export.bat
python tools\export_ir_nvs.py hardware_backups\ir\lg_ac_ir_2026-11-30_nvs.bin hardware_backups\ir\lg_ac_ir_2026-11-30.json
```
