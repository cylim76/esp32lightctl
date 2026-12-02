from pathlib import Path

root = Path(__file__).resolve().parents[1]
config = (root / "main/app_config.h").read_text(encoding="utf-8")
stage = (root / "main/stage_config.h").read_text(encoding="utf-8")
cmake = (root / "main/CMakeLists.txt").read_text(encoding="utf-8")
main = (root / "main/main.c").read_text(encoding="utf-8")
manager = (root / "main/rf433_manager.c").read_text(encoding="utf-8")
decoder = (root / "main/rf433_decoder.c").read_text(encoding="utf-8")
web = (root / "main/web_server.c").read_text(encoding="utf-8")
html = (root / "main/web/index.html").read_text(encoding="utf-8")

assert "APP_RF433_RX_GPIO                20" in config
assert "LIGHTGW_HAS_RF433        (LIGHTGW_STAGE >= 5)" in stage
assert all(name in cmake for name in ('"rf433_decoder.c"', '"rf433_gesture.c"',
                                      '"rf433_manager.c"', '"rf433_storage.c"'))
assert "rf433_manager_start" in main

for marker in (
    "rmt_new_rx_channel",
    "APP_RF433_RX_MIN_PULSE_NS",
    "APP_RF433_RX_END_GAP_NS",
    "RF433_LEARN_REPEATS_REQUIRED 3U",
    "rf433_frames_similar",
    "RF433_MAX_PULSES",
):
    assert marker in manager or marker in decoder, marker

for marker in (
    '"/api/rf433/status"',
    '"/api/rf433/learn"',
    '"/api/rf433/cancel"',
    '"/api/rf433/profile"',
    "authorized(req)",
    "raw_pulses",
    "320 short-lived heap allocations",
):
    assert marker in web, marker

for marker in (
    "433 遥控器",
    'id="rf433Status"',
    'id="rf433Raw"',
    "添加遥控器",
    "refreshRf433",
):
    assert marker in html, marker

assert "nvs_set" not in manager
assert "esp_partition_write" not in manager
storage = (root / "main/rf433_storage.c").read_text(encoding="utf-8")
assert "RF433_REMOTE_COUNT 6U" in (root / "main/rf433_gesture.h").read_text(encoding="utf-8")
assert "nvs_set_blob" in storage and "RF433_STORAGE_VERSION" in storage
assert "nvs_open_from_partition" in storage and "APP_IR_STORAGE_PARTITION" in storage
assert all(label in html for label in (
    "出口：开", "出口：关", "企划：开", "企划：关",
    "会议室：开", "会议室：关", "全部：开", "全部：关",
))
assert "空调：关闭" not in html
assert "RF433_ACTION_LIGHT_RIGHT_OFF" in manager
assert "action <= RF433_ACTION_LIGHT_RIGHT_OFF" in manager
assert "s_status.candidate_ready = false;" in manager
assert "memset(&s_status.candidate, 0, sizeof(s_status.candidate));" in manager
assert "single_json->valueint > RF433_ACTION_LIGHT_RIGHT_OFF" in web
assert 'type="button" class="rf-save"' in html
assert "还没有可保存的学习结果" in html
assert "operation:profile?.configured?'update':'save'" in html
assert html.index('id="rf433NameDialog"') > html.index("</main>")
print("RF433_CONTRACT_TEST PASS")
