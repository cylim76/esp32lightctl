# 构建说明与软件验证记录

## 固定工具链

- ESP-IDF `v5.5.4`（当前 Windows 主线；CI 容器仍对 5.5.x 兼容性做独立验证）
- ESP Zigbee SDK `esp-zigbee-lib 2.0.5`
- ESP Zigbee SDK 2.x 官方 1.x 兼容层暂时启用；不再直接依赖 `esp-zboss-lib`
- Espressif mDNS `1.14.1`
- 目标：`esp32c6`，Flash：8 MB
- 当前源码固件版本：`0.12.1-stage5` / `0.12.1-{core,core_sensor,core_cloud,full}`

当前发布只维护 Stage 5 与 FULL。`LIGHTGW_STAGE` 和 `LIGHTGW_VARIANT` 是 CMake cache 变量，每个构建目录生成独立 `sdkconfig`。配置集中在 `config/`，分区表集中在 `config/partitions/`；历史 Stage 1～4 记录保留在本文后半部分，但不再发布对应二进制。

## 2026-12-03 当前发布构建

使用 ESP-IDF 5.5.4 对整理后的当前源码执行真实构建：

| 目标 | 结果 | 应用大小 | 应用 SHA-256 | 硬件状态 |
|---|---|---:|---|---|
| Stage 5 | BUILD PASS | `0x170e30` | `69f364c40d8634f12349ea36fa916e1b9f79bfd5e9296f2042b3e5f77cd3c076` | 本次二进制 NOT YET HARDWARE TESTED |
| FULL | BUILD PASS | `0x22d500` | `371dc70ce964f399f1ba9f8dd64a52455e7ed80cc413cf3bf84787ed223b7503` | 本次二进制 NOT YET HARDWARE TESTED |

完整烧录文件与校验值位于 `firmware/stage5`、`firmware/full` 和 `firmware/SHA256SUMS.txt`。

## Windows 环境

备用 ESP32-C6 的专用 Zigbee Router 是 `router/` 下的独立子项目，不属于网关 Stage 或正式变体。构建与实测边界见 [ZIGBEE_ROUTER.md](ZIGBEE_ROUTER.md)：

```bat
router\build.bat
```

```bat
cd D:\RPA\ESP32\tools\esp-idf-5.5.4
export.bat
cd D:\RPA\ESP32\projects\esp32lightctl
build-stage5.bat
build-full.bat
```

等价的原生命令：

```bat
idf.py -B build-stage5 -D LIGHTGW_STAGE=5 build
idf.py -B build-full -D LIGHTGW_VARIANT=FULL build
```

不带参数执行 `idf.py build` 时默认构建 Stage 5，但推荐始终显式指定独立目录。

## Stage 边界

| Stage | 固件包含内容 | 软件构建可证明 | 必须上板验证 |
|---|---|---|---|
| 1 | NVS、首次/重新配网、DHCP、mDNS、Wi-Fi STA、NTP、Web、访问控制、诊断 | 条件编译和链接成功 | AP/STA、mDNS、页面、NVS、重连 |
| 2 | Stage 1 + Coordinator、建网、Permit Join、共存启用 | Zigbee API 与 Wi-Fi 共存配置可链接 | RF 共存、建网、允许入网 |
| 3 | Stage 2 + Active Endpoint、Simple Descriptor、Cluster/model 诊断 | 诊断路径可链接 | QBKG25LM 实际端点和 Cluster |
| 4 | Stage 3 + 映射确认后的控制、状态、调度器 | 完整集成路径可链接 | 三路映射、反馈、定时、长期稳定性 |
| 5 | Stage 4 + RMT RX/TX、两组红外码、独立 NVS、Web 与空调调度 | RMT API、存储、队列和完整集成可编译链接 | GPIO、电源、LG OFF 学习/重放、两台覆盖与共存 |

Stage 3 不会启用三路控制。Stage 4 也要求先在页面明确保存现场验证过的左/中/右端点，才会解锁控制；重新发现设备会再次锁定映射。

## 2026-11-03 真实构建结果

下表为 `0.4.0` 多时段调度版本的真实构建记录。任何构建结果都不代表硬件测试通过。

| Stage | 结果 | 应用大小 | 应用 SHA-256 |
|---|---|---:|---|
| 1 | PASS (BUILD ONLY) | 1,011,488 B (`0xf6f20`) | `aabd1c393d95422886a234faebe81105c8c6e35bf1c8ad934a9bb9227728fd27` |
| 2 | PASS (BUILD ONLY) | 1,370,080 B (`0x14e7e0`) | `57b706ca290158e81fc8ade896102ac71138b4198fe67f5206070aa7a464f81c` |
| 3 | PASS (BUILD ONLY) | 1,372,832 B (`0x14f2a0`) | `1dd589c476dde66ae8b60102b25088e0b4ef3adebec54f16d40145b0da65a622` |
| 4 | PASS (BUILD ONLY) | 1,382,544 B (`0x151890`) | `506c3e3e725eb5d6297612131953d8b7557912ab4f7fe0fa23a88136ac17c672` |

Stage 1～4 继续使用原分区表且已发布固件不修改。Stage 5 保持原 NVS、factory、Zigbee、coredump、`runtime_nvs` 和 `zigbee_nvs` 的地址不变，在其后追加 64KB 的 `ir_data`、`sensor_nvs` 和 `cloud_nvs`。所有 Stage 烧录地址仍为：bootloader `0x0`、partition table `0x8000`、factory app `0x10000`。

Stage 1～4 旧镜像已从当前工作树移除，但仍可从 Git 历史恢复。当前发布镜像位于 `firmware/stage5`、`firmware/full` 与 `firmware/router`，完整哈希见 `firmware/SHA256SUMS.txt`。bootloader 内含构建时间元数据，因此不同构建的 bootloader 哈希可能不同。

## 2026-11-03 Stage 5 最终回归构建

在加入 Stage 5 后，使用同一套源码和五个独立 build 目录依次执行 `build-stage.bat 1` 至 `build-stage.bat 5`，五次命令均以退出码 0 完成。Stage 1～4 下表哈希是本次源码回归产生的临时 build 输出；为遵守发布文件不变要求，没有覆盖 `firmware/stage1` ～ `firmware/stage4` 中已发布的镜像。

| Stage | 结果 | 应用大小 | 本次回归应用 SHA-256 |
|---|---|---:|---|
| 1 | PASS (BUILD ONLY) | 1,016,560 B (`0xf82f0`) | `28e77da7d3b2ae2023dc769e5adc5e9810a0679db10ddbca3edcfa9f57ff42db` |
| 2 | PASS (BUILD ONLY) | 1,375,168 B (`0x14fbc0`) | `c2abfb83fe4d3975f3c159b115d664fdcdcbb44db34eb93b288893ada42a82bd` |
| 3 | PASS (BUILD ONLY) | 1,377,904 B (`0x150670`) | `e908747f62a6c42b987b94d171bd997293d50f7a5b16d4d8947d6cbfb2f64cfe` |
| 4 | PASS (BUILD ONLY) | 1,387,632 B (`0x152c70`) | `0c7cdf7e9a818787b20fba3a6efa07a52f80358afe81679c2cebb2b2d8e6c39e` |
| 5 | PASS (BUILD ONLY) | 1,426,352 B (`0x15c3b0`) | `683a732d8467a2e18babc439c0e067b392b325e290ffbd681d220f46cebc53c6` |

Stage 5 最小应用分区为 3,145,728 B（`0x300000`），应用镜像剩余 1,719,376 B（约 55%）。红外收发、空调响应、电源稳定性以及 Wi-Fi/Zigbee/RMT 实际共存仍全部为 `NOT TESTED`。

## 2026-11-03 RTC 与按设备调度版本回归构建

版本 `0.6.0-stageN` 使用 ESP-IDF 5.5.1 对五个独立构建目录执行真实构建，全部退出码为 0。下列哈希对应本地 `build-stageN/esp32c6_light_gateway.bin`；没有覆盖 `firmware/` 中已发布镜像。

| Stage | 结果 | 应用大小 | 应用 SHA-256 |
|---|---|---:|---|
| 1 | PASS (BUILD ONLY) | 1,063,488 B (`0x103a40`) | `3d85b8ce7ab9ce2680b63807e0baca20b5d6ffb8f143bc4a730f0014f69a69f4` |
| 2 | PASS (BUILD ONLY) | 1,422,192 B (`0x15b370`) | `b946b416efcbeb2b1b252520d57178a4b2b5c568360a9c392efaff03a054f118` |
| 3 | PASS (BUILD ONLY) | 1,424,928 B (`0x15be20`) | `63863a04344e5b2fcbf65770767e0ba2abdd60b6ed35e78b50aa92b960665f33` |
| 4 | PASS (BUILD ONLY) | 1,434,896 B (`0x15e510`) | `2d768efb3ff2daf6d02904c8dd3dfc9f647cdf804320073cebb31b100f8a0004` |
| 5 | PASS (BUILD ONLY) | 1,470,848 B (`0x167180`) | `c1a28e4cdccdb67f52dfd4402ff1ec843efd1f17438fcb77d2385bd903a5c75a` |

同时执行 `tests/check_web_js.js` 及 `tests/simulate_time_scheduler.py`，网页脚本解析和 A～L 状态机情景均为 `SIMULATED PASS`。这些结果不是开发板、DS3231、QBKG25LM 或 LG 空调的硬件 PASS。

## 2026-11-03 Phase A 统一控制回归

版本 `0.7.0-stageN` 使用同一固定工具链真实执行五次 `idf.py build`，均以退出码 0 完成。哈希对应本地构建目录，没有改写 `firmware/` 中既有 Stage 1～5 发布镜像。

| Stage | 结果 | 应用大小 | 应用 SHA-256 |
|---|---|---:|---|
| 1 | PASS (BUILD ONLY) | 1,062,576 B (`0x1036b0`) | `911171a54a6bdecf141570cad366a8f8da30771809de4da15bf0f82cb01b06ae` |
| 2 | PASS (BUILD ONLY) | 1,423,328 B (`0x15b7e0`) | `d13746218b3af66389462580666dcf5e0270fec87bba358b127f1fe4f1f32a7e` |
| 3 | PASS (BUILD ONLY) | 1,426,624 B (`0x15c4c0`) | `da7719daeeb64fd76dc824ccbbe2dedba063a519728739b5f2a1a694fafe0557` |
| 4 | PASS (BUILD ONLY) | 1,440,144 B (`0x15f990`) | `3a8f56faff641ca1f173346383d27591ae445d77521a350656397e97e7411263` |
| 5 | PASS (BUILD ONLY) | 1,476,016 B (`0x1685b0`) | `b0246b04361c1f0d8ac7ec0d883858e23e8aa20a98ac14305173d75157990f35` |

另外对 `tests/phase_a_app` 执行真实 ESP-IDF 构建。它直接包含生产 C 状态缓存/命令状态模块；ESP32-C6 测试镜像为 111,680 B（`0x1b440`），SHA-256 `fae55b96d6538466c4aff0b00376a96f77c027a66e1c2e955318bda342ed1288`。8 项测试还使用 `sdkconfig.qemu` 构建为 ESP32-C3，并在 ESP-IDF 官方 QEMU 9.0.0 中实际执行，全部输出 `PASS`，结果记为 `SIMULATED PASS`。C6 目标板尚未烧录运行，硬件状态仍为 `NOT TESTED`。

QEMU 命令需要先安装 ESP-IDF 可选的 `qemu-riscv32` 工具，然后使用独立 `build-qemu` 目录；该模拟只验证与芯片无关的 C 状态逻辑，不验证 C6 外设或无线行为。

软件侧另有：网页内联 JavaScript 解析 `SIMULATED PASS`；时间/调度 A～L、每目标 8 条/总计 56 条、v2 迁移模型均为 `SIMULATED PASS`。所有 Zigbee、RMT、DS3231 和 RF 实物行为仍为 `NOT TESTED`。

## 2026-11-03 资源监控版本回归

版本 `0.8.0-stageN` 在五个独立 `build-resource-stageN` 目录中真实执行 `idf.py build`、`idf.py size` 和 `idf.py size-components`，15 个命令均以退出码 0 完成。应用大小和 SHA-256 如下；Flash、静态 DIRAM、组件贡献、RainMaker 前基线及双 OTA 候选规划见 [MEMORY_RESOURCE_REPORT.md](../testing/MEMORY_RESOURCE_REPORT.md)。没有覆盖 `firmware/` 中的既有发布镜像。

| Stage | 结果 | 应用大小 | Flash (`size`) | 静态 DIRAM | 应用 SHA-256 |
|---|---|---:|---:|---:|---|
| 1 | PASS (BUILD ONLY) | 1,069,504 B (`0x1051c0`) | 942,208 B | 159,960 B | `a9b04d071750b7113f848fdd79316d2dd2763e98f2f67634bb545bae05b645df` |
| 2 | PASS (BUILD ONLY) | 1,430,464 B (`0x15d3c0`) | 1,294,916 B | 191,198 B | `a27bd35e35ba16005e8a5baeb7a423a159c0b9bf387b27826607f0281b62d5f8` |
| 3 | PASS (BUILD ONLY) | 1,433,808 B (`0x15e0d0`) | 1,298,270 B | 191,198 B | `f5a1e2ae9363634ce62bd86c5739419a227fb2bd0edf58855ef79459fd713f0c` |
| 4 | PASS (BUILD ONLY) | 1,447,424 B (`0x161600`) | 1,311,876 B | 203,670 B | `86963ac01d47f347ac391408bfd17e35dd6666403fe33e8bfa71e30cbae90b66` |
| 5 | PASS (BUILD ONLY) | 1,483,408 B (`0x16a290`) | 1,343,568 B | 212,822 B | `d71d044c5f0973864473249e5336ec9788996835986bd8378b860612cc599ed5` |

这些数字只证明静态构建；Free Heap、Largest Free Block、任务栈、TLS/MQTT、配对和红外学习峰值尚未在目标板测量。

## 2026-11-03 存储安全与质量回归（0.9.0）

使用 ESP-IDF 5.5.1 在 `build-quality-stage1`～`build-quality-stage5` 中真实执行五次 `idf.py build`，并对五个 Stage 执行 `idf.py size` 与 `idf.py size-components`。全部命令退出码为 0；未覆盖 `firmware/` 中既有发布镜像。

| Stage | 结果 | 应用 `.bin` | Flash (`idf.py size`) | 静态 DIRAM | SHA-256 |
|---|---|---:|---:|---:|---|
| 1 | PASS (BUILD ONLY) | 1,076,416 B | 949,114 B | 160,356 B | `ccc64d3b6ad5963ce2d9756a79a50a2261fb7a4658e45b98fb28dafc6627b866` |
| 2 | PASS (BUILD ONLY) | 1,437,856 B | 1,302,316 B | 192,386 B | `bfcadad4dda22648f64e094bbb2c7d6c4b61941aae03994f0d41498d2f6aa2cc` |
| 3 | PASS (BUILD ONLY) | 1,441,232 B | 1,305,682 B | 192,386 B | `dc55fd7f7926ae131b77914b4040d2389c53e58ea525819d61e45db02c773190` |
| 4 | PASS (BUILD ONLY) | 1,457,392 B | 1,321,844 B | 206,738 B | `3639c525a9d005e1830a96bc115ad9f5f48d37960b0b344ffd7a8a83e42d9d7a` |
| 5 | PASS (BUILD ONLY) | 1,493,872 B | 1,354,022 B | 215,902 B | `35d32c750c6965861c3ed2ecb3ad4bce027784c716f58cdd46d5e6b36659ec8e` |

ESP32-C6 C 测试镜像同时真实构建通过；最终大小和 SHA-256 见 [QUALITY_TEST_REPORT.md](../testing/QUALITY_TEST_REPORT.md)。同一生产 C 逻辑在 Espressif ESP32-C3 QEMU 中执行；这是模拟器软件结果，不是 C6 硬件测试通过。

## 2026-11-03 模块化变体回归（0.10.0）

当前 `check-all.bat` 对 Stage 5、FULL 和生产 C 测试工程执行真实构建，并运行源码、接口、配置、文档链接和 JavaScript 检查。历史四种变体结果保留如下；当前发布哈希以 `firmware/SHA256SUMS.txt` 为准。

| 变体 | 结果 | 应用 `.bin` | Flash | 静态 DIRAM | SHA-256 |
|---|---|---:|---:|---:|---|
| CORE | PASS (BUILD ONLY) | 1,494,272 B | 1,354,422 B | 215,918 B | `2a84731adc2fd6999152415e1bd22112fa1292c0c0a0785302b591c980635e57` |
| CORE_SENSOR | PASS (BUILD ONLY) | 1,495,168 B | 1,355,312 B | 215,918 B | `f5bac787f51dfd64aa91d6ae4ddd867720f1c72b503902d0859ee35cb2147992` |
| CORE_CLOUD | PASS (BUILD ONLY) | 1,494,800 B | 1,354,956 B | 215,918 B | `019b828c607fb6d6b4bf8513ba53ef01a4028dd6c025253d17b8c35ae855c1c3` |
| FULL | PASS (BUILD ONLY) | 1,495,552 B | 1,355,696 B | 215,918 B | `36e9f1c50570dafe23e23ae40d28262ea5addb7fc8ae3239ce257c7e616b2e35` |

该表是 P1/P2 之前的历史基线：当时 Sensor 仅完成地址探测。当前传感器实现和增量构建结果见下一节；RainMaker 仍只完成统一控制服务适配边界。任何构建结果都不代表硬件通过。

## P1/P2 扩展管理与传感器驱动构建（2026-11-04）

`CORE_SENSOR` 在完整回归目录 `build-quality-variant-CORE_SENSOR` 执行真实 ESP-IDF 5.5.1 的 `build`、`size`、`size-components` 均通过。应用镜像 `1,532,480 B (0x176240)`，SHA-256 `49664690f1e88156f0613fb9840ded7229e12818359f6e898b9c39b3cdd0bdd5`，Flash non-RAM `1,392,126 B`，静态 DIRAM `217,848 B`，3 MiB 应用分区剩余约 51%。这次结果包含真实 BH1750/SHT31 驱动、运行时扩展 API 和 Web 页面。

生产 C 测试工程同时为 ESP32-C6 构建通过，并在 Espressif QEMU 9.0.0（ESP32-C3 模型）实际运行 18 项：原有状态缓存/存储/备份 16 项，加上 BH1750 换算/滤波和 SHT31 CRC/解码 2 项，输出 `PHASE_A_C_TEST SUMMARY PASS: 18 tests`。记为 SOFTWARE TEST PASS / SIMULATED PASS，不是传感器硬件通过。

## P3 RainMaker Classic 增量构建（2026-11-04）

使用 ESP-IDF 5.5.1、`espressif/esp_rainmaker 1.17.0`、`rmaker_common 1.9.0`，在独立目录执行真实 `build`、`size` 和 `size-components`：

| 变体 | 结果 | 应用 `.bin` | Flash Code | 静态 DIRAM | 应用分区余量 | SHA-256 |
|---|---|---:|---:|---:|---:|---|
| CORE_CLOUD | BUILD PASS | 1,868,800 B | 1,727,818 B | 218,210 B | 1,276,928 B（40%） | `d3f8bf5cb18d297330c4bab16e9be194ec235c06a7d6159ee4b7238d039e5bf3` |
| FULL | BUILD PASS | 1,877,408 B | 1,735,934 B | 219,740 B | 1,268,320 B（40%） | `d039af238725fcbe807da1022609f60a19e4ee3f3f8e456ffb60327c4c30a52b` |

这两个镜像包含真实 RainMaker Node/Claiming/MQTT/TLS SDK 路径及本地控制适配，不再是占位实现。静态构建只能证明链接和分区容量满足当前配置；Claiming、账户绑定、TLS 握手峰值、MQTT/App 行为和断云隔离仍为 CLOUD/HARDWARE NOT TESTED。

## 2026-11-04 配置备份与恢复回归（0.11.0）

`check-all.bat` 对 Stage 1～5 和四种命名变体实际执行 `build`、`size`、`size-components`，并完成存储/Web/变体/备份契约、调度模型、JavaScript 解析和 C6 测试镜像构建，最终输出 `CHECK_ALL PASS`。本轮没有覆盖 `firmware/` 中任何既有发布镜像。

| 构建 | 结果 | 应用 `.bin` | Flash | 静态 DIRAM | SHA-256 |
|---|---|---:|---:|---:|---|
| Stage 1 | PASS (BUILD ONLY) | 1,092,992 B | 965,688 B | 160,400 B | `974c8cddb877139c99a6ef899b804db5efbbaf0084de6c34c0c9bd29684753dc` |
| Stage 2 | PASS (BUILD ONLY) | 1,454,480 B | 1,318,934 B | 192,438 B | `6ed9f041591dfe75a9af23ae87adce4f7223ecd47158bba6209fb369d1d701d5` |
| Stage 3 | PASS (BUILD ONLY) | 1,457,952 B | 1,322,400 B | 192,438 B | `772ca2e35593c89d29c04c0b720d6fc339eac28dc20d29aaf23b25715e1be4a4` |
| Stage 4 | PASS (BUILD ONLY) | 1,473,920 B | 1,338,374 B | 206,790 B | `0d1bbdd3d70c7a915ffb078ccebeba4c3f03116b579ce3a150f1e83a21f652fd` |
| Stage 5 | PASS (BUILD ONLY) | 1,511,664 B | 1,371,812 B | 215,942 B | `b6212406cf5549ce47f69081915aeeacb967b88c444a2739a6c0351279d320b7` |
| CORE | PASS (BUILD ONLY) | 1,511,648 B | 1,371,796 B | 215,942 B | `c3e37f5e28247e4a069807806c98f72cfe64ad90de2410f3d2f1891a283fa155` |
| CORE_SENSOR | PASS (BUILD ONLY) | 1,512,512 B | 1,372,664 B | 215,942 B | `ac6f4f21d05035635341a27cf08d8ff640f2d4af5164035651394e25dc0fb485` |
| CORE_CLOUD | PASS (BUILD ONLY) | 1,512,176 B | 1,372,320 B | 215,942 B | `231dd4a8ed67b329b24fec1d2f9fb1d6d5593bedeb25833860d73e61b4adfb28` |
| FULL | PASS (BUILD ONLY) | 1,512,896 B | 1,373,048 B | 215,942 B | `496a4c31e30e8937c74188856e98085b64b74f291d079c66aa60ee45f7d4d21c` |

ESP32-C6 C 测试镜像为 126,992 B，SHA-256 `e50367269418bd87140b57a407e1ada78e0f43ec8a51f8ba178d4bb4d1d5d451`。同一生产 C 测试源在 ESP32-C3 QEMU 中实际运行 16/16 PASS，包括新增 SHA-256 已知向量和篡改拒绝；这是软件模拟结果，不是 ESP32-C6 硬件通过。

## P4 扩展配置备份增量构建（2026-11-04）

扩展配置加入同一导入事务后，使用 ESP-IDF 5.5.1 在四个独立目录顺序执行真实 `idf.py build`；随后以 `idf_size.py --format json2` 读取链接映射。不同变体不要在同一工作树内并行首次构建，因为 ESP-IDF Component Manager 会共同更新 `managed_components` 和 `dependencies.lock`；CI Job 使用隔离工作区，不受此限制。

| 变体 | 结果 | 应用 `.bin` | Flash Code | 静态 DIRAM | SHA-256 |
|---|---|---:|---:|---:|---|
| CORE | BUILD PASS | 1,527,936 B | 1,388,090 B | 216,318 B | `008196a4c9e5c644a780df370f0a37710becea1bd2391d3847accdb4c09486ca` |
| CORE_SENSOR | BUILD PASS | 1,537,376 B | 1,397,032 B | 217,848 B | `ee80dc07b06fad7f3539e6d1fcacb5e734da55ad187e896ed94f8f0d4e4a3606` |
| CORE_CLOUD | BUILD PASS | 1,875,552 B | 1,734,570 B | 218,210 B | `eb450887ad829e095c9f0ec7a6b9a1bca7d2717138d2b89a3adce339cfd2fd40` |
| FULL | BUILD PASS | 1,885,024 B | 1,743,546 B | 219,740 B | `b3f1a51bcbefaed4fccc6bc06dd5e76a7894abec98a9978c60b90ea5ee651f9a` |

本轮同时验证了已禁用传感器的配置读取路径：模块没有创建采样任务时，导出仍从 `sensor_nvs` 读取有效配置，不使用未初始化 RAM。以上均为本机构建结果，不代表配置导入断电、传感器或 RainMaker 硬件通过。

## 2026-11-06 Stage 1 实机修复回归

使用 ESP-IDF 5.5.1 执行 `check-all.bat`，真实构建 C6 C 测试镜像、Stage 1～5 以及 CORE、CORE_SENSOR、CORE_CLOUD、FULL；每个生产固件均执行 `idf.py build`、`size` 和 `size-components`，全部退出码为 0。构建目录独立，未覆盖既有 `firmware/` 发布文件。

| 构建 | 结果 | 应用 `.bin` | Flash non-RAM | 静态 DIRAM | SHA-256 |
|---|---|---:|---:|---:|---|
| Stage 1 | BUILD PASS | 1,114,800 B | 987,486 B | 160,840 B | `6b168d22a4e8fc7f22a978ed812d2b1d6431f5d7f691386e474718d2c14a186b` |
| Stage 2 | BUILD PASS | 1,476,480 B | 1,340,928 B | 192,878 B | `23cb2ea83ef03c4392f3b12262704adf8072416586df761c76f9452cc60e1572` |
| Stage 3 | BUILD PASS | 1,479,824 B | 1,344,280 B | 192,878 B | `2c63cb16b870c0eb3c506e0ba36a3177f247b90901a9aee69923786376dc3d3d` |
| Stage 4 | BUILD PASS | 1,495,840 B | 1,360,296 B | 207,230 B | `137a56284a8d83f734f58a8e5ef430796c4053c52c996ab3b4f408d768794a56` |
| Stage 5 | BUILD PASS | 1,533,520 B | 1,393,666 B | 216,382 B | `de1032f1e2ef02dedd959a265ed851ccdabd3979e287db4345c8105bee5b2206` |
| CORE | BUILD PASS | 1,533,504 B | 1,393,650 B | 216,382 B | `e92d2c0755e791f5eaf404738b4f910cdb46d1c252888fd6c5bff2e6cf5486c2` |
| CORE_SENSOR | BUILD PASS | 1,542,944 B | 1,402,592 B | 217,912 B | `fdfa5ef0fdfe6bc82e17b1c3f70f89f6ade319e18f8cf063e92b54674b245fea` |
| CORE_CLOUD | BUILD PASS | 1,876,896 B | 1,735,908 B | 218,286 B | `95e604a65fec3ca963d55c777ee145bf51e2ab32b5f8436181fa037e5d14d215` |
| FULL | BUILD PASS | 1,886,352 B | 1,744,876 B | 219,816 B | `8f3e7257e1b9e76cc1024709c69928270769222dee69a1bd40c79c4101ebeffb` |

Stage 1 已烧录 ESP32-C6-DevKitC-1-N8 实机并完成启动、Wi-Fi、DHCP、NTP 和持续空闲运行复测。表内其余结果仍仅表示本地软件构建，不代表相应硬件功能通过。

## 2026-11-16 Zigbee SDK 2.0.5 迁移回归（0.12.0）

使用 ESP-IDF 5.5.1、`esp-zigbee-lib 2.0.5` 和最终源码，对五个 Stage 与四种正式变体分别执行真实 `build`、`size`、`size-components`。本机 `ccache` 启动编译器异常，因此自动检查显式使用 `idf.py --no-ccache`；这不改变固件内容。下表仅表示本地软件构建通过。

| 构建 | 应用 `.bin` | Flash non-RAM | 静态 DIRAM | SHA-256 |
|---|---:|---:|---:|---|
| Stage 1 | 1,128,208 B | 1,000,900 B | 160,840 B | `d77de467f2c5e02209bb60fd43a8b0e18079f4f19783672accab8ba14617407c` |
| Stage 2 | 1,384,496 B | 1,248,772 B | 187,398 B | `444972c4d2a079cb7f2dc7bc25b475945b1b29b73230a746a63692721cc58510` |
| Stage 3 | 1,388,976 B | 1,253,238 B | 187,414 B | `49aaa9616e7fff07c5c010690e8a55853109474a7c80975f1e724eb94c035724` |
| Stage 4 | 1,403,296 B | 1,267,564 B | 201,766 B | `e7a550ccc086c1ce6237fedfc07d934ff8bd2b97d2529cdbcf1f9ba4c3117115` |
| Stage 5 | 1,441,184 B | 1,301,132 B | 210,934 B | `87f15412062e63f4718f9e84525f5bcb7bad0ef5de4cc3f41574dfc17e3655ad` |
| CORE | 1,441,168 B | 1,301,124 B | 210,934 B | `7065a61bd9a6fd140080d6aa74ced26da5afd966fbab0a2ed4c1f3d75543e5b2` |
| CORE_SENSOR | 1,450,656 B | 1,310,106 B | 212,464 B | `676a2df9019bb10bac9073169800cc441e3e53949191cba0ab96b0d31769e6eb` |
| CORE_CLOUD | 1,779,920 B | 1,638,456 B | 213,110 B | `706d713b0246a200f4d18cbaaa2e5a701ad94697476385c8f40a34d601bffb6d` |
| FULL | 1,789,392 B | 1,647,436 B | 214,640 B | `f593df00fd490d1b71b008bb20965214cca3d8224a3f52c9e224cc34b6365d2b` |

## 2026-11-30 CORE_SENSOR 实机准备与全量回归（0.12.1）

在加入手动“全部开启”、传感器首个有效样本诊断及固定扩展分区地址后，`check-all.bat` 对所有构建执行真实 `build`、`size`、`size-components` 并最终输出 `CHECK_ALL PASS`。云端变体通过 Espressif 官方组件仓库解析 RainMaker 依赖。下表是构建结果，不等同于所有功能的硬件通过。

| 构建 | 应用 `.bin` | Flash non-RAM | 静态 DIRAM | SHA-256 |
|---|---:|---:|---:|---|
| Stage 1 | 1,137,152 B | 1,009,844 B | 160,840 B | `678488e09ca491b7521ee648d0f88f7f262563e660f9bdde0ae36725d67251f6` |
| Stage 2 | 1,395,872 B | 1,260,146 B | 187,398 B | `ed00f259b9d9063adaf89b1424738d0814a2c071432a020df043d35ec2f07c9a` |
| Stage 3 | 1,400,816 B | 1,265,086 B | 187,414 B | `a27f2f51ed215187cd600409d48e8bbd0ebf0b97c93193953ea66c0a69e1d5a5` |
| Stage 4 | 1,415,440 B | 1,279,712 B | 201,766 B | `820ad021373fc8d850ed4a460377a5e7fb3a14643606de82fbd2280b7dbc378d` |
| Stage 5 | 1,453,344 B | 1,313,290 B | 210,934 B | `8d96e99301b5afcbf6bd0f78c6b58637cd0783fa08af75ba52d02c56cbef993d` |
| CORE | 1,453,328 B | 1,313,274 B | 210,934 B | `90de877e64772c0e95c3673c72f147aa9e6610a33597c4bf4e4feb7a39d31db2` |
| CORE_SENSOR | 1,463,312 B | 1,322,778 B | 212,456 B | `742e51a772a7f5e2d2c828d328e39b28265276b8355494dc7f0b2a5cfad1a1a6` |
| CORE_CLOUD | 1,791,792 B | 1,650,324 B | 213,118 B | `4440e9a0d9206e066c3b2ae7c7164dfd2d0560ed9877d7796a07239acc5053b5` |
| FULL | 1,801,696 B | 1,659,742 B | 214,640 B | `e96f4639daddf44d8b8bcc7ff3b54a8648347fd61d36b60857513bdee0b852a5` |

COM9 实机已非擦除烧录同源码的 CORE_SENSOR 镜像；DS3231、BH1750、SHT31 基础采样通过，具体硬件边界见 `HARDWARE_TEST_RECORD.md`。手动“全部开启”尚未实际触发，保持 `NOT TESTED`。

实机写入的是同源独立目录 `build-zb2-stage4` 的 `0.12.0-stage4` 镜像，SHA-256 `fb3bbb82bf66a67db0d6429e953d7f4780d4be8d8610b6573619fa2c487fc3eb`。不同 build 目录的构建时间元数据会使镜像 SHA-256 不同；两者不能混用作逐字节相等证明。Zigbee 2.x 兼容层弃用告警、D1 自动恢复、传感器、红外和 RainMaker 真实行为仍需分别硬件验证。

## RXB5 433 MHz 软件准备构建（2026-12-02）

使用 ESP-IDF 5.5.4、GCC 14.2.0、esp-zigbee-lib 2.0.5，在全新独立目录真实构建：

| 构建 | 结果 | 应用 `.bin` | 应用分区余量 | SHA-256 |
|---|---|---:|---:|---|
| Stage 5 | BUILD PASS | 1,480,096 B (`0x1695a0`) | 53% | `6313e3597b0334c20256863071215142dbc414692f2f65f26df815451374eeed` |
| FULL | BUILD PASS | 2,251,872 B (`0x225c60`) | 28% | `a59970e10c9312cd5b8c5fed121a1d7234bdb3d18440f44131b81bd095bdcf70` |

### RF433 六遥控器管理增量构建（2026-12-02）

本轮使用 ESP-IDF 5.5.4 真实构建；开发板未连接，因此没有执行烧录或新增硬件 PASS。

| 构建 | 结果 | 应用 `.bin` | Flash Code | 静态 DIRAM | 应用分区余量 | SHA-256 |
|---|---|---:|---:|---:|---:|---|
| Stage 5 | BUILD PASS | 1,492,480 B (`0x16c600`) | 1,347,770 B | 221,918 B | 53% | `32d778feb4af1e362162601dc9a300a29c7b8c76606e9adbde79721a9887e640` |
| FULL | BUILD PASS | 2,264,224 B (`0x228ca0`) | 2,090,956 B | 253,342 B | 28% | `d21d6d964b3a215072250fa80a2c308c7b2bdd638475e928420d2ec16e110fa5` |

RF433 契约测试、Flash/NVS 静态审计、Web JavaScript 解析、变体契约和 CI 工作流契约均 PASS。单击/双击/长按状态机此前已在真实 ESP32-C6 C 测试镜像中运行通过；六遥控器 NVS 恢复和灯光动作的现场端到端测试仍为 NOT TESTED。

FULL 的 `idf.py size`：Flash Code 2,078,602 B；静态 DIRAM 248,766 B（BSS 75,608 B、Data 19,424 B、IRAM Text 153,734 B）；总镜像内容 2,251,760 B。该数字只表示静态链接结果，RXB5 接收、学习时的运行时 Heap 和任务栈仍需上板测量。

ESP32-C6 生产 C 测试镜像真实构建通过，包含 EV1527-like、PT2262-like、抖动匹配和 RAW 捕获相位偏移测试。Windows 本机 QEMU 9.2.2 下载完成后因系统加载错误退出，故本轮不把 C 测试运行标记为 QEMU PASS；GitHub Actions 保留动态测试计数和实际 QEMU 执行。所有源码/接口/存储/备份/时间/扩展/RainMaker 契约、调度模拟与 Web JavaScript 解析均实际执行 PASS。未烧录本轮固件，RXB5 硬件状态为 `NOT TESTED`。

## 局域网设备控制 API 构建（2026-12-02）

当前正式构建范围仅保留 Stage 5 与 FULL；Stage 1～4 及 CORE 系列不再由本地 `check-all.bat` 或 GitHub Actions 构建和发布。

| 固件 | 结果 | BIN 大小 | 应用分区余量 | SHA-256 |
|---|---|---:|---:|---|
| Stage 5 (`0.12.1-stage5`) | BUILD PASS | 1,508,752 B | 1,636,976 B（52%） | `ebb153d9aaaee297b90643b7fc5d369be39b57a1356b85723692161cc0580400` |
| FULL (`0.12.1-full`) | BUILD PASS | 2,280,496 B | 865,232 B（28%） | `3136a4ab6a7f515c6d5fd5684abc01b45d63699c4057cc72e30f17debfeadfab` |

Stage 5 的 `check_sizes.py` 报告镜像 `0x170590`、3 MiB 应用分区剩余 `0x18fa70`；FULL 报告镜像 `0x22cc30`、剩余 `0xd33d0`。生产 C 测试固件已针对 ESP32-C6 与 ESP32-C3 编译通过；本地 QEMU 运行器未安装，动态执行由 GitHub Actions 完成。小智机器人端到端调用仍为 `NOT TESTED`。
