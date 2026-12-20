param([Parameter(Mandatory=$true)][ValidateSet('lan','vpn','maintenance')][string]$mode, [string]$BuildPrefix = "build-validation-v1")
$mode=$mode.ToLowerInvariant()
if(-not (Test-Path -LiteralPath 'tools/validation/check_build.py')){throw 'Run from project root'}
$env:IDF_COMPONENT_OFFLINE='1'
$env:IDF_CCACHE_ENABLE='0'
$env:CCACHE_DISABLE='1'
$env:PYTHONUTF8='1'
$d="sdkconfig.defaults;tools/validation/sdkconfig.p4-v3.defaults;tools/validation/sdkconfig.$(if($mode -eq 'lan'){'lan'}else{'vpn'}).defaults"
if($mode -notin 'lan','vpn'){$d+=';tools/validation/sdkconfig.maintenance.defaults'}
$b="$BuildPrefix-$mode"
$s="$b.config"
if ((Test-Path -LiteralPath $b) -or (Test-Path -LiteralPath $s)) {throw 'Preserve existing builds. Use a clean workspace.'}
if ([IO.File]::ReadAllBytes((Resolve-Path components/web_ui/index.html)) -contains 13) {throw 'Use LF line endings in the embedded web asset.'}
python tools/validation/check_release_lock.py
if ($LASTEXITCODE){exit 1}
python "$env:IDF_PATH/tools/idf.py" --no-ccache -B $b -D "SDKCONFIG=$s" -D "SDKCONFIG_DEFAULTS=$d" -D IDF_TARGET=esp32p4 build *> "$b.log"
if ($LASTEXITCODE){exit 1}
$checkMode=if($mode -in 'lan','vpn'){$mode}else{'maintenance'}
python tools/validation/check_release_lock.py $b
if ($LASTEXITCODE){exit 1}
python tools/validation/check_build.py $checkMode $s $b *> "$b.check"
exit $LASTEXITCODE
