param(
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$ForwardArgs
)

$exePath = Join-Path $PSScriptRoot 'release\pa22x_rebulid.exe'
if (-not (Test-Path $exePath)) {
    exit 1
}

$env:PA22X_INTERNAL_TOOLS = 'pa22x_lab'
& $exePath --internal-tools @ForwardArgs
exit $LASTEXITCODE
