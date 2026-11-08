$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
if (-not (Test-Path "node_modules")) {
    npm install --no-fund --no-audit
}
npm run dev
