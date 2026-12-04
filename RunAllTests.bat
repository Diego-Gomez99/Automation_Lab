@echo off
echo ===================================================
echo   1. Building Automation_LabEditor (Win64 Development)
echo ===================================================

set BUILD_BAT="C:\Program Files\Epic Games\UE_5.4\Engine\Build\BatchFiles\Build.bat"
set EDITOR_CMD="C:\Program Files\Epic Games\UE_5.4\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
set PROJECT_PATH="D:\Unreal_Engine_Automation\Automation_Lab\Automation_Lab.uproject"
set REPORT_PATH="D:\Unreal_Engine_Automation\Automation_Lab\Saved\Automation\Reports"
set LOG_FILE="%REPORT_PATH%\AutomationTestResults.log"

call %BUILD_BAT% Automation_LabEditor Win64 Development %PROJECT_PATH% -waitmutex

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [ERROR] Build FAILED! Fix compilation errors before running tests.
    exit /b 1
)

echo.
echo ===================================================
echo   2. Running Unreal Engine 5.4 Automation Suite
echo ===================================================

if not exist %REPORT_PATH% mkdir %REPORT_PATH%

%EDITOR_CMD% %PROJECT_PATH% -ExecCmds="Automation RunTests AutomationLab; Quit" -unattended -nopause -nullrhi -nosplash -abslog=%LOG_FILE% -ReportExportPath=%REPORT_PATH%

powershell -Command "$log = Get-Content '%REPORT_PATH%\AutomationTestResults.log'; $failures = ($log | Select-String -Pattern 'Result=\{Fail\}|Error:\s+Expected|HealthPickupTest\.cpp') -join [Environment]::NewLine; $fullSummary = ($log | Select-String -Pattern 'Test Completed\. Result=|Error:\s+Expected|HealthPickupTest\.cpp') -join [Environment]::NewLine; $hasFail = -not [string]::IsNullOrWhiteSpace($failures); if ([string]::IsNullOrWhiteSpace($failures)) { $failures = 'No failures detected.' }; if ([string]::IsNullOrWhiteSpace($fullSummary)) { $fullSummary = 'No test summary lines found.' }; $status = if ($hasFail) { 'FAILED' } else { 'SUCCESS' }; $cssClass = if ($hasFail) { 'fail' } else { 'success' }; $html = '<html><head><title>UE5 Test Report</title><style>body{font-family:Segoe UI,sans-serif;background:#1e1e1e;color:#ddd;padding:24px;max-width:1100px;margin:auto;} pre{background:#252526;padding:15px;border-radius:6px;overflow-x:auto;border-left:4px solid #555;line-height:1.45;} .fail-box{border-left-color:#f44747;color:#ff9e9e;} .success{color:#4ec9b0;} .fail{color:#f44747;} summary{cursor:pointer;color:#9cdcfe;margin-top:20px;font-weight:bold;}</style></head><body><h1 class=\"' + $cssClass + '\">Automation Test Report - ' + $status + '</h1><hr><h3>Failed Tests &amp; Assertions:</h3><pre class=\"fail-box\">' + $failures + '</pre><details><summary>Check out all the execured tests</summary><pre>' + $fullSummary + '</pre></details></body></html>'; Set-Content -Path '%REPORT_PATH%\index.html' -Value $html; if ($hasFail) { exit 1 }"

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [ERROR] One or more automation tests FAILED! Check %REPORT_PATH%\index.html
    echo ==========================================
    echo FAILED TESTS AND ASSERTIONS FROM LOG:
    echo ==========================================
    powershell -NoProfile -ExecutionPolicy Bypass -Command "if (Test-Path '%REPORT_PATH:"=%\AutomationTestResults.log') { Select-String -Path '%REPORT_PATH:"=%\AutomationTestResults.log' -Pattern 'Result=\{Fail\}|Error:\s+Expected|Error:' | ForEach-Object { $_.Line } }"
    echo ==========================================
    if not defined GITHUB_ACTIONS start "" "%REPORT_PATH:"=%\index.html"
    exit /b 1
)

echo.
echo [SUCCESS] All tests passed! Check %REPORT_PATH%\index.html
start "" "%REPORT_PATH%\index.html"
exit /b 0