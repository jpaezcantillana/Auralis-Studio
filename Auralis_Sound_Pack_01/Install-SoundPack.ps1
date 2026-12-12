[CmdletBinding()]
param(
    [string]$Destination = (Join-Path $env:APPDATA 'Auralis Studio\SoundFonts')
)

$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

function Write-Info([string]$Message) { Write-Host "[AURALIS] $Message" -ForegroundColor Cyan }
function Write-Ok([string]$Message) { Write-Host "[OK] $Message" -ForegroundColor Green }
function Get-FileSha256([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant() }

function Download-File([string[]]$Urls, [string]$OutputPath, [Int64]$MinimumBytes = 1000000) {
    if (Test-Path -LiteralPath $OutputPath) {
        $existing = Get-Item -LiteralPath $OutputPath
        if ($existing.Length -ge $MinimumBytes) {
            Write-Ok "Ya existe: $($existing.Name) ($([Math]::Round($existing.Length / 1MB, 1)) MB)"
            return
        }
        Remove-Item -LiteralPath $OutputPath -Force
    }

    $lastError = $null
    foreach ($url in $Urls) {
        try {
            Write-Info "Descargando $([IO.Path]::GetFileName($OutputPath)) desde $url"
            Invoke-WebRequest -Uri $url -OutFile $OutputPath -UseBasicParsing -Headers @{ 'User-Agent' = 'AuralisStudio-SoundPack/1.0' }
            $item = Get-Item -LiteralPath $OutputPath
            if ($item.Length -lt $MinimumBytes) {
                throw "El archivo descargado es demasiado pequeño ($($item.Length) bytes)."
            }
            return
        }
        catch {
            $lastError = $_
            if (Test-Path -LiteralPath $OutputPath) { Remove-Item -LiteralPath $OutputPath -Force }
            Write-Host "  Fuente no disponible; se probará la siguiente." -ForegroundColor Yellow
        }
    }
    throw "No se pudo descargar $OutputPath. Último error: $lastError"
}

New-Item -ItemType Directory -Force -Path $Destination | Out-Null
$work = Join-Path $env:TEMP ('AuralisSoundPack_' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $work | Out-Null

try {
    Write-Info "Carpeta de destino: $Destination"

    # 1) YDP Grand Piano SF2 (CC BY 3.0).
    $ydpArchive = Join-Path $work 'YDP-GrandPiano.tar.bz2'
    $ydpUrls = @(
        'https://freepats.zenvoid.org/Piano/YDP-GrandPiano/grand-piano-YDP-20160804.tar.bz2',
        'https://freepats.zenvoid.org/Piano/YDP-GrandPiano/YDP-GrandPiano-SF2-20160804.tar.bz2'
    )
    Download-File -Urls $ydpUrls -OutputPath $ydpArchive -MinimumBytes 10000000

    $tar = Get-Command tar.exe -ErrorAction SilentlyContinue
    if (-not $tar) { throw 'No se encontró tar.exe. En Windows 10/11 instala/activa la utilidad tar del sistema.' }
    $ydpExtract = Join-Path $work 'ydp-extracted'
    New-Item -ItemType Directory -Force -Path $ydpExtract | Out-Null
    & $tar.Source -xjf $ydpArchive -C $ydpExtract
    if ($LASTEXITCODE -ne 0) { throw 'No se pudo extraer el archivo YDP Grand Piano.' }
    $ydpFile = Get-ChildItem -Path $ydpExtract -Filter '*.sf2' -File -Recurse | Select-Object -First 1
    if (-not $ydpFile) { throw 'El paquete YDP se extrajo, pero no se encontró ningún archivo .sf2.' }
    $ydpTarget = Join-Path $Destination 'YDP_Grand_Piano.sf2'
    Copy-Item -LiteralPath $ydpFile.FullName -Destination $ydpTarget -Force
    Write-Ok "Piano instalado: $ydpTarget"

    # 2) MuseScore General SF3 (MIT). Pin the file hash published by the source mirror.
    $msTarget = Join-Path $Destination 'MuseScore_General.sf3'
    $msUrl = 'https://huggingface.co/MuScriptor/assets/resolve/7755beb2da7cb1d3c663ff4a9ad0d0e99437f78f/MuseScore_General.sf3'
    $msExpectedSha = '5b85b6c2c61d10b2b91cddd41efcce7b25cd31c8271d511c73afafbef20b6fa3'
    if ((Test-Path -LiteralPath $msTarget) -and ((Get-FileSha256 $msTarget) -eq $msExpectedSha)) {
        Write-Ok 'MuseScore_General.sf3 ya existe y su SHA-256 coincide.'
    }
    else {
        if (Test-Path -LiteralPath $msTarget) { Remove-Item -LiteralPath $msTarget -Force }
        $msTemp = Join-Path $work 'MuseScore_General.sf3'
        Download-File -Urls @($msUrl) -OutputPath $msTemp -MinimumBytes 20000000
        $actualSha = Get-FileSha256 $msTemp
        if ($actualSha -ne $msExpectedSha) {
            throw "La verificación SHA-256 de MuseScore General falló. Esperado: $msExpectedSha; recibido: $actualSha"
        }
        Copy-Item -LiteralPath $msTemp -Destination $msTarget -Force
        Write-Ok "Banco General MIDI instalado: $msTarget"
    }

    Write-Host ''
    Write-Ok 'Instalación del paquete finalizada.'
    Write-Host "Carpeta: $Destination"
    Write-Host 'En Auralis Studio, agrega/carga los archivos SF2 y SF3 desde esta carpeta.'
}
finally {
    if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue }
}
