$ErrorActionPreference='Stop'
$fw=(Resolve-Path (Join-Path $PSScriptRoot '../../firmware')).Path
$zip=Join-Path $fw 'BK7258-PCB1_2-StarryNight.zip'
$files=@((Join-Path $fw 'all-app_starry_install.bin'),(Join-Path $fw 'all-app_starry_app.bin'),(Join-Path $PSScriptRoot 'install.ps1'),(Join-Path $PSScriptRoot 'verify.ps1'),(Join-Path $PSScriptRoot 'README.md'))
$manifest=Get-Content -Raw -LiteralPath $files[2]
foreach($bin in $files[0..1]){
    if(!$manifest.Contains((Get-FileHash $bin).Hash)){throw "Hash in install.ps1 needs update for $bin"}
}
Compress-Archive -LiteralPath $files -DestinationPath $zip -Force
$bundle=[IO.Compression.ZipFile]::OpenRead($zip)
try{
    if ($bundle.Entries.Count -ne $files.Count){throw 'Files missing'}
    foreach($file in $files){
        $entry=$bundle.GetEntry([IO.Path]::GetFileName($file))
        $stream=$entry.Open()
        try{
            if ((Get-FileHash -InputStream $stream).Hash -ne (Get-FileHash $file).Hash){throw "Invalid entry: $file"}
            Write-Output "PASS $($entry.Name) $($entry.Length)"
        } finally {$stream.Dispose()}
    }
} finally {$bundle.Dispose()}
Get-FileHash -LiteralPath $zip
