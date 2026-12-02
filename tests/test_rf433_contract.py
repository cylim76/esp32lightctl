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
assert '"rf433_decoder.c"' in cmake and '"rf433_manager.c"' in cmake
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
    "authorized(req)",
    "raw_pulses",
    "320 short-lived heap allocations",
):
    assert marker in web, marker

for marker in (
    "433MHz 接收与学习",
    'id="rf433Status"',
    'id="rf433Raw"',
    "开始学习（30秒）",
    "refreshRf433",
):
    assert marker in html, marker

assert "nvs_set" not in manager
assert "esp_partition_write" not in manager
print("RF433_CONTRACT_TEST PASS")
