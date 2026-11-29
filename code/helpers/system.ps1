# system.ps1 - this PC's facts for a player's report (2026-11-29): data\logs\system.txt, "key: value" lines, which
# SEND LOGS and SAVE LOGS pack with the run's logs.  Player reports (a black picture on an old Intel driver, a
# touchscreen, DXVK's DLLs, a kit under OneDrive) needed facts no log had.  play.py starts it at every start with no
# window and never waits on it; a query stuck past WCCF_SYSTEM_LIMIT seconds (15) ends it, and what was found is
# written with one "error:" line.  NEVER the PC's name, the user's name, serials, MAC or IP addresses or folder paths:
# folders get yes/no only.
#   env: WCCF_SYSTEM_OUT (the file), WCCF_KIT, WCCF_GAME (extracted\), WCCF_SEAT (seat1\)
#   powershell -NoProfile -ExecutionPolicy Bypass -File code\helpers\system.ps1
$limit = if ($env:WCCF_SYSTEM_LIMIT) { [double]$env:WCCF_SYSTEM_LIMIT } else { 15 }
$lines = [Collections.ArrayList]::Synchronized((New-Object Collections.ArrayList))

$native = @'
using System;
using System.Runtime.InteropServices;
[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
public struct WccfDisplayDevice {
    public int cb;
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string DeviceName;
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string DeviceString;
    public int StateFlags;
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string DeviceID;
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string DeviceKey;
}
[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
public struct WccfDevMode {
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmDeviceName;
    public short dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
    public int dmFields, dmPositionX, dmPositionY, dmDisplayOrientation, dmDisplayFixedOutput;
    public short dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate;
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmFormName;
    public short dmLogPixels;
    public int dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency;
    public int dmICMMethod, dmICMIntent, dmMediaType, dmDitherType, dmReserved1, dmReserved2, dmPanningWidth, dmPanningHeight;
}
[StructLayout(LayoutKind.Sequential)]
public struct WccfPowerStatus {
    public byte ACLineStatus, BatteryFlag, BatteryLifePercent, SystemStatusFlag;
    public int BatteryLifeTime, BatteryFullLifeTime;
}
public static class WccfSys {
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    public static extern bool EnumDisplayDevices(string device, int n, ref WccfDisplayDevice dd, int flags);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    public static extern bool EnumDisplaySettings(string device, int mode, ref WccfDevMode dm);
    [DllImport("user32.dll")] public static extern int GetSystemMetrics(int index);
    [DllImport("kernel32.dll")] public static extern bool GetSystemPowerStatus(out WccfPowerStatus s);
}
'@

$work = {
    param($lines, $native, $kit, $game, $seat)
    function put($key, $value) { [void]$lines.Add("${key}: $value") }
    function yn($b) { if ($b) { 'yes' } else { 'no' } }
    function f($fmt) { [string]::Format([Globalization.CultureInfo]::InvariantCulture, $fmt, [object[]]$args) }
    function try_($key, [scriptblock]$what) {     # one fact that fails is "unknown"; never its message (paths)
        try { & $what } catch { put $key ('unknown (' + $_.Exception.GetType().Name + ')') }
    }
    function pci($id) { if ($id -match 'VEN_([0-9A-F]{4})&DEV_([0-9A-F]{4})') { "VEN_$($matches[1]) DEV_$($matches[2])" } }

    try_ 'windows' {
        $v = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion' -ErrorAction Stop
        $name = $v.ProductName
        if ([int]$v.CurrentBuild -ge 22000) { $name = $name -replace 'Windows 10', 'Windows 11' }   # 11 still says 10
        put 'windows' $name
        put 'windows version' $(if ($v.DisplayVersion) { $v.DisplayVersion } else { $v.ReleaseId })
        put 'windows build' ('{0}.{1}' -f $v.CurrentBuild, $v.UBR)
        put 'windows bits' $(if ([Environment]::Is64BitOperatingSystem) { 64 } else { 32 })
    }
    try_ 'display language' { put 'display language' (Get-UICulture).Name }
    try_ 'system locale' { put 'system locale' (Get-WinSystemLocale).Name }
    try_ 'cpu' {
        $c = @(Get-CimInstance Win32_Processor -ErrorAction Stop)
        put 'cpu' (($c | ForEach-Object { $_.Name.Trim() } | Select-Object -Unique) -join ' + ')
        put 'cpu cores' (f '{0} cores, {1} threads' ($c | Measure-Object NumberOfCores -Sum).Sum `
                                                     ($c | Measure-Object NumberOfLogicalProcessors -Sum).Sum)
    }
    try_ 'ram' {
        $os = Get-CimInstance Win32_OperatingSystem -ErrorAction Stop
        put 'ram' (f '{0:0.0} GB total, {1:0.0} GB free' ($os.TotalVisibleMemorySize / 1MB) ($os.FreePhysicalMemory / 1MB))
    }

    $primary = $null
    try_ 'displays' {
        Add-Type -TypeDefinition $native -ErrorAction Stop
        $attached, $i = @(), 0
        while ($true) {
            $d = New-Object WccfDisplayDevice
            $d.cb = [Runtime.InteropServices.Marshal]::SizeOf($d)
            # [NullString]: a plain $null reaches a [string] parameter as "", which names no device
            if (-not [WccfSys]::EnumDisplayDevices([NullString]::Value, $i, [ref]$d, 0)) { break }
            if ($d.StateFlags -band 1) { $attached += , $d }                 # DISPLAY_DEVICE_ATTACHED_TO_DESKTOP
            $i++
        }
        put 'displays' $attached.Count
        $n = 0
        foreach ($d in $attached) {
            $n++
            $m = New-Object WccfDevMode
            $m.dmSize = [Runtime.InteropServices.Marshal]::SizeOf($m)
            $mode = if ([WccfSys]::EnumDisplaySettings($d.DeviceName, -1, [ref]$m)) {    # ENUM_CURRENT_SETTINGS
                f '{0}x{1} at {2} Hz' $m.dmPelsWidth $m.dmPelsHeight $m.dmDisplayFrequency } else { 'mode unknown' }
            $isPrimary = ($d.StateFlags -band 4) -ne 0                         # DISPLAY_DEVICE_PRIMARY_DEVICE
            if ($isPrimary) { $script:primary = pci $d.DeviceID }
            put "display $n" ("$mode, on $($d.DeviceString)" + $(if ($isPrimary) { ', primary' } else { '' }))
        }
    }
    try_ 'scale' {
        # shortcut: the scale Windows applied at sign-in (the main display's), not each display's; upgrade with
        # GetDpiForMonitor when a report needs the second display's
        $dpi = (Get-ItemProperty 'HKCU:\Control Panel\Desktop\WindowMetrics' -ErrorAction Stop).AppliedDPI
        put 'scale' $(if ($dpi) { f '{0} dpi ({1} %)' $dpi ([int]($dpi * 100 / 96)) } else { '96 dpi (100 %)' })
    }
    try_ 'graphics adapters' {
        $vc = @(Get-CimInstance Win32_VideoController -ErrorAction Stop)
        put 'graphics adapters' $vc.Count
        $n = 0
        foreach ($a in $vc) {
            $n++
            $id = pci $a.PNPDeviceID
            $pkg = @($a.InstalledDisplayDrivers -split ',' | ForEach-Object {
                if ($_ -match 'FileRepository\\([^\\]+)\\') { $matches[1] } } | Select-Object -First 1)
            put "graphics $n" (f '{0}, {1}, driver {2} of {3}, package {4} ({5}), primary display {6}' $a.Name `
                $(if ($id) { $id } else { 'no PCI id' }) $a.DriverVersion `
                $(if ($a.DriverDate) { $a.DriverDate.ToString('yyyy-MM-dd') } else { 'unknown' }) `
                $(if ($pkg) { $pkg[0] } else { 'unknown' }) $a.InfFilename `
                $(if (-not $script:primary) { 'unknown' } else { yn ($id -eq $script:primary) }))
        }
    }
    try_ 'touchscreen' {
        $digitizer = [WccfSys]::GetSystemMetrics(94)                            # SM_DIGITIZER: NID_INTEGRATED/EXTERNAL_TOUCH
        put 'touchscreen' (f '{0} ({1} touch points)' (yn ($digitizer -band 3)) ([WccfSys]::GetSystemMetrics(95)))
    }
    try_ 'audio output' {
        $on = @(Get-ChildItem 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\MMDevices\Audio\Render' -ErrorAction Stop |
                Where-Object { ((Get-ItemProperty $_.PSPath -ErrorAction SilentlyContinue).DeviceState -band 0xF) -eq 1 })   # ACTIVE; high bits: flags
        put 'audio output' (f '{0} ({1} active)' (yn $on.Count) $on.Count)
    }
    try_ 'd3dx9_40.dll (DirectX June 2010)' {
        $sys = if ([Environment]::Is64BitOperatingSystem) { 'SysWOW64' } else { 'System32' }   # the game is 32-bit
        put 'd3dx9_40.dll (DirectX June 2010)' (yn (Test-Path (Join-Path $env:windir "$sys\d3dx9_40.dll")))
    }
    foreach ($w in ([ordered]@{ 'game folder' = $game; 'seat1' = $seat }).GetEnumerator()) {
        try_ "graphics dlls, $($w.Key)" {                                      # DXVK and other replacements
            if (-not $w.Value) { put "graphics dlls, $($w.Key)" 'unknown (no folder)'; return }
            $found = foreach ($dll in 'd3d9.dll', 'dxgi.dll', 'd3d11.dll') {
                $p = Join-Path $w.Value $dll
                if (Test-Path -LiteralPath $p) {
                    $fi = Get-Item -LiteralPath $p
                    f '{0} {1} bytes version {2}' $dll $fi.Length $(if ($fi.VersionInfo.FileVersion) { $fi.VersionInfo.FileVersion } else { 'none' })
                }
            }
            put "graphics dlls, $($w.Key)" $(if ($found) { @($found) -join '; ' } else { 'none' })
        }
    }
    $oneDrive = @($env:OneDrive, $env:OneDriveConsumer, $env:OneDriveCommercial) | Where-Object { $_ }
    $desktop = @([Environment]::GetFolderPath('Desktop'), [Environment]::GetFolderPath('CommonDesktopDirectory')) | Where-Object { $_ }
    function under($path, $roots) {
        if (-not $path) { return $false }
        $p = $path.TrimEnd('\') + '\'
        foreach ($r in $roots) { if ($p.StartsWith($r.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) { return $true } }
        return $false
    }
    foreach ($w in ([ordered]@{ kit = $kit; game = $game }).GetEnumerator()) {
        try_ "free space, $($w.Key) drive" {
            $root = [IO.Path]::GetPathRoot($w.Value)
            if ($root -notmatch '^[A-Za-z]:') { put "free space, $($w.Key) drive" 'unknown (not a drive letter)'; return }
            $d = New-Object IO.DriveInfo $root
            put "free space, $($w.Key) drive" (f '{0} {1:0.0} GB free of {2:0.0} GB' $root.Substring(0, 2) ($d.AvailableFreeSpace / 1GB) ($d.TotalSize / 1GB))
        }
        put "$($w.Key) under OneDrive" (yn ((under $w.Value $oneDrive) -or ("$($w.Value)\" -match '\\OneDrive( - [^\\]*)?\\')))
        put "$($w.Key) on the Desktop" (yn (under $w.Value $desktop))
    }
    try_ 'antivirus' {
        $av = @(Get-CimInstance -Namespace root/SecurityCenter2 -ClassName AntiVirusProduct -ErrorAction Stop)
        put 'antivirus' $(if ($av) { ($av | ForEach-Object { $_.displayName + $(if ($_.productState -band 0x1000) { ' (on)' } else { ' (off)' }) }) -join '; ' } else { 'none listed' })
    }
    try_ 'defender exclusions for the game' {
        $ex = @((Get-MpPreference -ErrorAction Stop).ExclusionPath | Where-Object { $_ })
        if ($ex -match '^N/A') { put 'defender exclusions for the game' 'unknown (needs administrator)'; return }
        $want = @($game, $seat) | Where-Object { $_ }
        $have = @($want | Where-Object { under $_ $ex })
        put 'defender exclusions for the game' $(if (-not $want) { 'unknown (no folder)' } elseif ($have.Count -eq $want.Count) { 'yes' } elseif ($have) { 'partly' } else { 'no' })
    }
    try_ 'on battery' {
        $s = New-Object WccfPowerStatus
        if (-not [WccfSys]::GetSystemPowerStatus([ref]$s)) { throw 'no power status' }
        put 'on battery' $(if ($s.BatteryFlag -eq 128) { 'no (no battery)' } elseif ($s.ACLineStatus -eq 0) { 'yes' } elseif ($s.ACLineStatus -eq 1) { 'no' } else { 'unknown' })
    }
    try_ 'power plan' {
        $t = (powercfg /getactivescheme) -join ' '
        put 'power plan' $(if ($t -match '([0-9a-fA-F-]{36})\s+\((.*)\)') { "$($matches[2]) ($($matches[1]))" } else { 'unknown' })
    }
}

$ps = [PowerShell]::Create()
[void]$ps.AddScript($work).AddArgument($lines).AddArgument($native).AddArgument($env:WCCF_KIT).AddArgument($env:WCCF_GAME).AddArgument($env:WCCF_SEAT)
$run = $ps.BeginInvoke()
$done = $run.AsyncWaitHandle.WaitOne([int]($limit * 1000))
if (-not $done) { [void]$lines.Add("error: the queries took over $limit s - stopped, the facts above were found") }
$text = [string[]]$lines.ToArray()
foreach ($name in $env:USERPROFILE, $env:USERNAME, $env:COMPUTERNAME) {   # a power plan or product named after them
    if ($name -and $name.Length -ge 3) { $text = $text -replace [regex]::Escape($name), '_' }
}
try {
    [IO.File]::WriteAllLines($env:WCCF_SYSTEM_OUT, $text, (New-Object Text.UTF8Encoding $false))
} catch { [Environment]::Exit(2) }
[Environment]::Exit($(if ($done) { 0 } else { 1 }))
