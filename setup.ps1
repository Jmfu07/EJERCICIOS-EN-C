# setup.ps1 - Prepara el compilador C/C++ en Windows para este proyecto.
#
# Uso (desde PowerShell, en la carpeta del proyecto):
#   powershell -ExecutionPolicy Bypass -File .\setup.ps1
#
# Que hace, en orden:
#   1. Si g++ ya esta en el PATH, no hace nada.
#   2. Si existe tools\w64devkit\bin, lo agrega al PATH del usuario.
#   3. Si detecta TDM-GCC o MSYS2 en rutas comunes, ofrece agregarlo al PATH.
#   4. Si no hay nada, descarga w64devkit (GCC portable) a tools\ y lo agrega al PATH.
#
# No requiere permisos de administrador. Reinicia VS Code/terminal al terminar.

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$root = $PSScriptRoot
if (-not $root) { $root = Get-Location }

function Add-ToUserPath([string]$binDir) {
    $userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
    if ($userPath -split ';' -contains $binDir) {
        Write-Host "Ya estaba en el PATH del usuario: $binDir" -ForegroundColor DarkGray
    } else {
        $answer = Read-Host "Agregar '$binDir' al PATH del usuario? (s/n)"
        if ($answer -notmatch '^[sSyY]') {
            Write-Host "Omitido. Agrega la ruta manualmente o usa la opcion de variable de entorno del README." -ForegroundColor Yellow
            return
        }
        [Environment]::SetEnvironmentVariable('Path', "$binDir;$userPath", 'User')
        Write-Host "Agregado al PATH del usuario." -ForegroundColor Green
    }
    # Reflejar tambien en esta sesion
    if ($env:Path -split ';' -notcontains $binDir) { $env:Path = "$binDir;$env:Path" }
}

function Test-Toolchain([string]$binDir) {
    if (-not (Test-Path (Join-Path $binDir 'g++.exe'))) { return $false }
    Write-Host ""
    Write-Host "Compilador encontrado en: $binDir" -ForegroundColor Green
    & (Join-Path $binDir 'g++.exe') --version | Select-Object -First 1
    if (-not (Test-Path (Join-Path $binDir 'gdb.exe'))) {
        Write-Host "AVISO: no hay gdb.exe ahi; la depuracion (F5) no funcionara." -ForegroundColor Yellow
        Write-Host "En MSYS2 instalalo con: pacman -S mingw-w64-ucrt-x86_64-gdb" -ForegroundColor Yellow
    }
    Add-ToUserPath $binDir
    return $true
}

Write-Host "=== Setup C/C++ para Windows ===" -ForegroundColor Cyan

# 1. Ya hay g++ en el PATH?
$cmd = Get-Command g++ -ErrorAction SilentlyContinue
if ($cmd) {
    Write-Host "g++ ya esta disponible en el PATH:" -ForegroundColor Green
    g++ --version | Select-Object -First 1
    if (-not (Get-Command gdb -ErrorAction SilentlyContinue)) {
        Write-Host "AVISO: gdb no esta en el PATH; la depuracion (F5) no funcionara." -ForegroundColor Yellow
    }
    Write-Host "Nada que hacer. Ya puedes compilar con Ctrl+Shift+B." -ForegroundColor Green
    exit 0
}

# 2. w64devkit local del proyecto (tools\w64devkit)
$localBin = Join-Path $root 'tools\w64devkit\bin'
if (Test-Path (Join-Path $localBin 'g++.exe')) {
    if (Test-Toolchain $localBin) { exit 0 }
}

# 3. Instalaciones comunes de TDM-GCC / MSYS2 / MinGW
$candidates = @(
    'C:\TDM-GCC-64\bin',
    'C:\TDM-GCC-32\bin',
    'C:\msys64\ucrt64\bin',
    'C:\msys64\mingw64\bin',
    'C:\msys64\clang64\bin',
    'C:\MinGW\bin',
    'D:\TDM-GCC-64\bin',
    'D:\msys64\ucrt64\bin',
    "$env:USERPROFILE\scoop\apps\mingw\current\bin",
    "$env:LOCALAPPDATA\Programs\w64devkit\bin"
)
foreach ($bin in $candidates) {
    if (Test-Path (Join-Path $bin 'g++.exe')) {
        if (Test-Toolchain $bin) { exit 0 }
    }
}

# 4. Descargar w64devkit (GCC + gdb + make, portable, sin instalacion)
Write-Host ""
Write-Host "No se encontro ningun compilador." -ForegroundColor Yellow
$answer = Read-Host "Descargar w64devkit (~80 MB) a tools\w64devkit? (s/n)"
if ($answer -notmatch '^[sSyY]') {
    Write-Host "Cancelado. Instala TDM-GCC o MSYS2 y vuelve a ejecutar este script." -ForegroundColor Yellow
    exit 1
}

Write-Host "Consultando la ultima version de w64devkit..."
$headers = @{ 'User-Agent' = 'cpp-vscode-setup' }
$release = Invoke-RestMethod -Uri 'https://api.github.com/repos/skeeto/w64devkit/releases/latest' -Headers $headers
# v1.x publicaba .zip; v2.x publica un autoextraible .7z.exe. Soportar ambos.
$asset = $release.assets | Where-Object { $_.name -match 'x64.*\.(zip|7z\.exe)$' } | Select-Object -First 1
if (-not $asset) {
    $asset = $release.assets | Where-Object { $_.name -match '\.(zip|7z\.exe)$' } | Select-Object -First 1
}
if (-not $asset) { throw "No se encontro un asset .zip o .7z.exe en la ultima release de w64devkit." }

$toolsDir = Join-Path $root 'tools'
New-Item -ItemType Directory -Path $toolsDir -Force | Out-Null
$dlPath = Join-Path $toolsDir $asset.name

Write-Host "Descargando $($asset.name) ($([math]::Round($asset.size / 1MB)) MB)..."
Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $dlPath -Headers $headers

Write-Host "Extrayendo..."
if ($asset.name -match '\.zip$') {
    Expand-Archive -Path $dlPath -DestinationPath $toolsDir -Force
} else {
    # Autoextraible 7z: -y = sin preguntas, -o = directorio destino
    $p = Start-Process -FilePath $dlPath -ArgumentList '-y', "`"-o$toolsDir`"" -Wait -PassThru
    if ($p.ExitCode -ne 0) { throw "El extractor de w64devkit termino con codigo $($p.ExitCode)." }
}
Remove-Item $dlPath

$binDir = Join-Path $toolsDir 'w64devkit\bin'
if (-not (Test-Path (Join-Path $binDir 'g++.exe'))) {
    throw "La extraccion no produjo tools\w64devkit\bin\g++.exe; revisa el zip descargado."
}

if (Test-Toolchain $binDir) {
    Write-Host ""
    Write-Host "Listo! Reinicia VS Code (o la terminal) y compila con Ctrl+Shift+B." -ForegroundColor Green
    Write-Host "Nota: tools\ esta en .gitignore; el compilador no se sube al repo." -ForegroundColor DarkGray
}
