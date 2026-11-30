from pathlib import Path

root = Path(__file__).resolve().parents[1]
types = (root / "main/ir_types.h").read_text(encoding="utf-8")
policy = (root / "main/ir_control_policy.c").read_text(encoding="utf-8")
control = (root / "main/device_control.c").read_text(encoding="utf-8")
web = (root / "main/web_server.c").read_text(encoding="utf-8")
html = (root / "main/web/index.html").read_text(encoding="utf-8")
scheduler = (root / "main/scheduler.c").read_text(encoding="utf-8")

for marker in (
    "IR_ACTIVE_OFF_CODE_SLOT_COUNT 1",
    "IR_SLOT_COOL_ON",
    "IR_SLOT_HEAT_ON",
    "IR_COOL_ON_SLOT_MASK",
    "IR_HEAT_ON_SLOT_MASK",
):
    assert marker in types, marker

assert "return 1U << IR_SLOT_AC1_OFF" in policy
assert "slot == IR_SLOT_COOL_ON || slot == IR_SLOT_HEAT_ON" in policy
assert "device_control_submit_ir_scene" in control
assert "device_control_submit_ir_scene" not in scheduler
assert "ir_control_policy_off_mask" in control
assert "manual ON scene" in web

for marker in (
    'id="irHeatButton"', 'class="heat"', "☀", "制热",
    'id="irCoolButton"', 'class="cool"', "❄", "制冷",
    'id="irOffButton"', "关闭", "LG空调遥控器",
    'id="irLearnButton"', "开始学习", 'data-panel="logs"',
):
    assert marker in html, marker

assert "irSendScene(3)" in html and "irSendScene(2)" in html
assert "slot_mask:1" in html
assert "slot_mask:3" not in html
assert 'id="irCarrier"' not in html
assert 'id="irDuty"' not in html
assert 'id="irSlot"' not in html
assert "学习必须使用遥控器明确" not in html
assert "空调定时统一在上方" not in html
assert html.index('id="devicesCard"') < html.index('id="irCard"') < html.index("办公室环境") < html.index('id="routersCard"')
assert "确认关闭全部照明" not in html
assert '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 2v10">' in html
assert "device-head-actions" in html
assert "刷新开关状态（只读，不会开关灯）" in html
assert 'class="router-age"' in html and "updateRouterAges" in html
print("IR_SCENE_CONTRACT_TEST PASS")
