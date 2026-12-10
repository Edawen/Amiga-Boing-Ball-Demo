# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
param(
    [Parameter(Mandatory = $true)][int]$EditorPid,
    [Parameter(Mandatory = $true)][string]$OutputCsv,
    [int]$Seconds = 1840,
    [int]$Interval = 60,
    [string]$State = "continuous",
    [string]$LogPath = "Saved/Logs/Demo_Amiga_Boing.log"
)

# Report board memory and WDDM allocations separately. Missing counters stay blank.
$watch = [Diagnostics.Stopwatch]::StartNew()
$sample = 0
do {
    $process = Get-Process -Id $EditorPid -ErrorAction Stop
    $boardValues = @("", "")
    if (Get-Command nvidia-smi -ErrorAction SilentlyContinue) {
        $board = nvidia-smi --query-gpu=memory.used,utilization.gpu --format=csv,noheader,nounits --id=0
        if ($LASTEXITCODE -eq 0) { $boardValues = $board -split ',' }
    }
    $wddm = @(Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory -ErrorAction SilentlyContinue |
        Where-Object Name -Like "pid_${EditorPid}_*")
    $log = if (Test-Path -LiteralPath $LogPath) { Get-Content -LiteralPath $LogPath -Tail 1200 }
    $last = $log | Where-Object { $_ -match 'LogBoingSimulation:.*simulated_s=' } | Select-Object -Last 1
    $sim = if ($last) { [regex]::Match($last, 'simulated_s=([0-9.]+)').Groups[1].Value }
    [pscustomobject]@{
        utc = [DateTimeOffset]::UtcNow.ToString('o')
        state = $State
        elapsed_s = [math]::Round($watch.Elapsed.TotalSeconds, 3)
        editor_pid = $EditorPid
        working_set_bytes = $process.WorkingSet64
        private_commit_bytes = $process.PrivateMemorySize64
        handles = $process.HandleCount
        threads = $process.Threads.Count
        board_vram_mib = $boardValues[0].Trim()
        board_gpu_percent = $boardValues[1].Trim()
        wddm_dedicated_bytes = $(if ($wddm.Count) { ($wddm | Measure-Object DedicatedUsage -Sum).Sum })
        wddm_shared_bytes = $(if ($wddm.Count) { ($wddm | Measure-Object SharedUsage -Sum).Sum })
        wddm_commit_bytes = $(if ($wddm.Count) { ($wddm | Measure-Object TotalCommitted -Sum).Sum })
        last_logged_sim_s = $sim
    } | Export-Csv -LiteralPath $OutputCsv -Append -NoTypeInformation
    $sample++
    if ($watch.Elapsed.TotalSeconds -ge $Seconds) { break }
    $next = [math]::Min($sample * $Interval, $Seconds)
    $delay = [math]::Max(0, $next - $watch.Elapsed.TotalSeconds)
    if ($delay -gt 0) { Start-Sleep -Milliseconds ([int]($delay * 1000)) }
} while ($true)


