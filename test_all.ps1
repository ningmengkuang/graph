# Run every verifier under tools/.
#
#   powershell -ExecutionPolicy Bypass -File test_all.ps1
#
# Exit code 0 == every correctness check passed. This is the single command the
# README advertises, so keep it green before every commit.

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$outDir = Join-Path $root 'build'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

# name = output executable name, src = single-translation-unit test harness
$tests = @(
    @{ name = 'sssp'; src = 'tools/sssp_verify/sssp_test.cpp' },
    @{ name = 'mst';  src = 'tools/mst_verify/mst_test.cpp' }
)

Push-Location $root
$failed = @()
try
{
    foreach ($t in $tests)
    {
        $exe = Join-Path $outDir ($t.name + '_test.exe')
        Write-Host ("== " + $t.name + " ==") -ForegroundColor Cyan
        & g++ -std=c++20 -O2 -Wall -Wextra $t.src -o $exe
        if ($LASTEXITCODE -ne 0)
        {
            Write-Host ("compile failed: " + $t.src) -ForegroundColor Red
            $failed += ($t.name + ' (compile)')
            continue
        }
        & $exe
        if ($LASTEXITCODE -ne 0)
        {
            Write-Host ("checks failed: " + $t.src) -ForegroundColor Red
            $failed += ($t.name + ' (run)')
        }
    }
}
finally
{
    Pop-Location
}

if ($failed.Count -gt 0)
{
    Write-Host ("FAILED: " + ($failed -join ', ')) -ForegroundColor Red
    exit 1
}
Write-Host "ALL PASSED" -ForegroundColor Green
exit 0
