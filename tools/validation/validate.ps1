param(
    [ValidateSet('Quick','Development','Release')][string]$Mode = 'Quick',
    [switch]$Fresh
)
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '../..')
try {
    $env:PYTHONUTF8 = '1'
    $env:PYTHONDONTWRITEBYTECODE = '1'
    $arguments = @('tools/validation/validate.py', $Mode)
    if ($Fresh) { $arguments += '--fresh' }
    & python @arguments
    exit $LASTEXITCODE
} finally {
    Pop-Location
}
