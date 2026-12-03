from pathlib import Path

root = Path(__file__).resolve().parents[1]
web = (root / "main/web_server.c").read_text(encoding="utf-8")
auth = (root / "main/local_api_auth.c").read_text(encoding="utf-8")
token = (root / "main/local_api_token.c").read_text(encoding="utf-8")
page = (root / "main/web/index.html").read_text(encoding="utf-8")
cmake = (root / "main/CMakeLists.txt").read_text(encoding="utf-8")
docs = (root / "docs/guides/LOCAL_CONTROL_API.md").read_text(encoding="utf-8")

for route in (
    "/api/local-api/info",
    "/api/local-api/token",
    "/api/v1/status",
    "/api/v1/control",
    "/api/v1/control/result",
):
    assert route in web

assert 'httpd_req_get_hdr_value_len(req, "X-LightGW-Token")' in web
assert 'memcmp(authorization, "Bearer ", 7)' in web
assert 'local_api_auth_verify(token)' in web
assert '"429 Too Many Requests"' in web and "250000LL" in web
assert 'device_control_submit_target_state(target' in web
assert 'device_control_submit_ir_scene' in web
assert 'AC does not accept generic on or toggle' in web
assert 'status.valid ? local_api_state_name(status.state) : "unknown"' in web

assert 'nvs_set_blob(nvs, LOCAL_API_NVS_DIGEST_KEY, digest' in auth
assert 'nvs_set_str' not in auth
assert 'memset(output, 0, LOCAL_API_TOKEN_HEX_LENGTH + 1)' in auth
assert 'difference |=' in token
assert 'local_api_token.c' in cmake and 'local_api_auth.c' in cmake

assert 'id="localApiTokenOutput"' in page
assert 'rotateLocalApiToken' in page and 'revokeLocalApiToken' in page
assert '机器人 API 密钥（仅生成时显示一次）' in page
assert 'X-LightGW-Token' in docs and 'Authorization: Bearer' in docs
assert '不能证明空调实际状态' in docs

print("LOCAL_API_CONTRACT_TEST PASS")
