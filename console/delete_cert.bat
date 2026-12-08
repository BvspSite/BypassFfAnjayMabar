@echo off
setlocal enabledelayedexpansion
title Delete CA Certificate

set "ADB_PATH="
if exist "C:\Program Files\BlueStacks_msi5\HD-Adb.exe" set "ADB_PATH=C:\Program Files\BlueStacks_msi5\HD-Adb.exe"
if not defined ADB_PATH if exist "C:\Program Files\BlueStacks_nxt\HD-Adb.exe" set "ADB_PATH=C:\Program Files\BlueStacks_nxt\HD-Adb.exe"
if not defined ADB_PATH if exist "C:\Program Files\platform-tools\adb.exe" set "ADB_PATH=C:\Program Files\platform-tools\adb.exe"
if not defined ADB_PATH set "ADB_PATH=adb.exe"

echo [*] Using ADB: "%ADB_PATH%"

for /f "tokens=1,2" %%A in ('""%ADB_PATH%" devices"') do (
    if "%%B"=="device" (
        echo [*] Target device: %%A
        "%ADB_PATH%" -s %%A shell "/system/xbin/bstk/su 0 sh -c 'rm -f /system/etc/security/cacerts/c8750f0d.0 /system/etc/security/cacerts/8bbe0e8d.0 /system/etc/security/cacerts/a532ee1e.0 /system/etc/security/cacerts/597a331f.0; umount /system/etc/security/cacerts 2>/dev/null'"
        echo [+] Certificates removed from %%A!
    )
)

echo.
echo [+] Completed!
pause
