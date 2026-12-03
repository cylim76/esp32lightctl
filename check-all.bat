@echo off
setlocal
cd /d "%~dp0"

if not defined IDF_PATH call "%~dp0load-idf-env.bat"
if not defined IDF_PATH (
  echo ERROR: ESP-IDF environment is not active.
  exit /b 2
)

python tests\static_storage_check.py || exit /b 1
python tests\test_web_storage_contract.py || exit /b 1
python tests\test_web_polling_contract.py || exit /b 1
python tests\test_variant_contract.py || exit /b 1
python tests\test_variant_rollback.py || exit /b 1
python tests\test_backup_contract.py || exit /b 1
python tests\test_auth_contract.py || exit /b 1
python tests\test_local_api_contract.py || exit /b 1
python tests\test_time_manager_contract.py || exit /b 1
python tests\test_zigbee_startup_contract.py || exit /b 1
python tests\test_zigbee_migration_contract.py || exit /b 1
python tests\test_backup_restore.py || exit /b 1
python tests\test_ir_scene_contract.py || exit /b 1
python tests\test_rf433_contract.py || exit /b 1
python tests\test_ci_workflow.py || exit /b 1
python tests\test_delivery_docs.py || exit /b 1
python tests\test_docs_links.py || exit /b 1
python tests\test_release_artifacts.py || exit /b 1
python tests\test_extension_runtime_contract.py || exit /b 1
python tests\test_rainmaker_contract.py || exit /b 1
python tests\simulate_time_scheduler.py || exit /b 1

if defined NODE_EXE goto have_node
if exist "%~dp0..\..\tools\node-v22.23.5-win-x64\node.exe" (
  set "NODE_EXE=%~dp0..\..\tools\node-v22.23.5-win-x64\node.exe"
  goto have_node
)
if exist "%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe" (
  set "NODE_EXE=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe"
  goto have_node
)
where node >nul 2>nul || goto no_node
if not defined NODE_EXE set "NODE_EXE=node"
:have_node
"%NODE_EXE%" tests\check_web_js.js || exit /b 1

pushd tests\phase_a_app
idf.py --no-ccache -B build-quality-c6 -DIDF_TARGET=esp32c6 build || (popd & exit /b 1)
popd

idf.py --no-ccache -B build-quality-stage5 -D LIGHTGW_STAGE=5 build || exit /b 1
idf.py --no-ccache -B build-quality-stage5 size || exit /b 1
idf.py --no-ccache -B build-quality-stage5 size-components || exit /b 1

idf.py --no-ccache -B build-quality-full -D LIGHTGW_VARIANT=FULL build || exit /b 1
idf.py --no-ccache -B build-quality-full size || exit /b 1
idf.py --no-ccache -B build-quality-full size-components || exit /b 1

python tests\report_build_metrics.py || exit /b 1

echo CHECK_ALL PASS
endlocal
exit /b 0

:no_node
echo ERROR: Node.js is required for the embedded Web JavaScript syntax check.
echo Set NODE_EXE to the full path of node.exe and run check-all.bat again.
exit /b 2
