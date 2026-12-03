# 局域网设备控制 API

该接口用于未来的小智机器人或其他受信任的局域网设备调用。它复用网关现有的 Device Control Service，不直接操作 Zigbee 栈，也不会改变 Aqara D1 的配对信息。

## 启用和密钥

1. 使用管理员账户登录网关 Web 页面。
2. 打开“备份”页的“局域网设备控制 API”。
3. 点击“生成 / 更换密钥”，立即复制显示的 64 位密钥。
4. 网关只在生成时返回明文，NVS 中仅保存 SHA-256 摘要。再次生成会立即使旧密钥失效；“停用 API”会撤销当前密钥。

密钥不属于配置备份内容。不要把它放入 URL、日志或 Git 仓库。当前管理页面和 API 使用本地 HTTP，部署时应只允许受信任的办公室局域网访问。

请求可以使用任一认证头：

```http
X-LightGW-Token: <64位密钥>
```

或：

```http
Authorization: Bearer <64位密钥>
```

## 控制

`POST /api/v1/control`，请求体为 JSON：

```json
{"target":"exit","action":"on"}
```

照明目标和动作：

| target | 含义 | action |
|---|---|---|
| `exit` | 出口 | `on` / `off` |
| `planning` | 企划 | `on` / `off` |
| `meeting` | 会议室 | `on` / `off` |
| `all_lights` | 三路照明 | `on` / `off` |

空调目标和动作：

| target | 含义 | action |
|---|---|---|
| `ac1` | 空调 1 | `off` |
| `ac2` | 空调 2 | `off` |
| `ac_group` | 空调组 | `off` / `cool` / `heat` |

空调不接受普通 `on` 或 Toggle。`cool`、`heat` 必须使用已经学习并现场验证的完整状态码。红外响应只代表“已发送”，不能证明空调实际状态。

接受请求时返回：

```json
{"ok":true,"command_id":123,"status":"PENDING"}
```

相邻控制请求至少间隔 250 ms。机器人必须保存 `command_id`，而不是把 HTTP 202/200 等同于设备已经动作。

## 查询结果和状态

查询命令结果：

```http
GET /api/v1/control/result?id=123
```

返回 `PENDING`、`SENT`、`CONFIRMED` 或 `FAILED`，并包含 `terminal`、`actual_state` 和 `detail`。Zigbee 只有收到本次操作对应的新鲜反馈才会报告确认；旧缓存或回读超时不能用于认定成功。

查询网关、三路照明及可用环境传感器的可信状态：

```http
GET /api/v1/status
```

当状态过期或回读超时时，`valid=false` 且 `state=unknown`。机器人应明确告知用户“指令已提交”或“状态未知”，不能虚报成功。

响应中的 `environment` 包含：

- `lux_valid` 与 `lux`：BH1750 的过滤后照度；无有效新鲜数据时 `lux=null`；
- `climate_valid`、`temperature_c`、`humidity_percent` 与 `temperature_trend`：SHT31 温湿度和短期趋势；无有效新鲜数据时数值为 `null`、趋势为 `UNKNOWN`。

机器人只能在对应 `*_valid=true` 时报告测量值，不能继续使用传感器掉线前的旧数据。

## curl 示例

```bat
curl -X POST http://192.168.1.195/api/v1/control ^
  -H "Content-Type: application/json" ^
  -H "X-LightGW-Token: YOUR_64_HEX_TOKEN" ^
  -d "{\"target\":\"all_lights\",\"action\":\"off\"}"

curl http://192.168.1.195/api/v1/control/result?id=123 ^
  -H "X-LightGW-Token: YOUR_64_HEX_TOKEN"
```

小智机器人尚未进行实机联调；当前交付只完成网关端接口、认证和软件测试。机器人完成后仍需测试同网段发现、重复语音抑制、超时、断网和网关 IP 变化。
