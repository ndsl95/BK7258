# Requires the BKFIL loader and the PCB1_2 common font bank originally installed on this board.
param([string]$Port='COM14',
      [string]$Loader='H:\BK7258\tools\BKFIL\windows\bk_loader\bk_loader.dist\bk_loader.exe')
$ErrorActionPreference='Stop'
if(!(Test-Path -LiteralPath $Loader -PathType Leaf)){throw "Missing BKFIL loader $Loader"}
$hashes = [ordered]@{
    install='1D0FCA11672686BC9F0505922D2B0953E69FFA0A7A52DD6AFC6427C9349F533E'
    app='A42B5FA63B6565C27DD84D95196CDA0D17A0D9DE40A759E171DB951AC7E9C8BE'
}
foreach($key in $hashes.Keys){
    $file=Join-Path $PSScriptRoot "all-app_starry_$key.bin"
    if((Get-FileHash -LiteralPath $file).Hash -ne $hashes[$key]){throw "Image mismatch $file"}
}
function Invoke-ThemeDownload([string]$Stage) {
    $file=Join-Path $PSScriptRoot "all-app_starry_$Stage.bin"
    $log=Join-Path $PSScriptRoot "flash-$Stage.log"
    Write-Host "Writing $Stage on $Port. Keep power connected."
    & $Loader download -p $Port -b 921600 -i $file -s 0x0 -e 0 -r *> $log
    if($LASTEXITCODE -ne 0 -or !(Select-String -Path $log -SimpleMatch 'Download complete, all pass.')){
        throw "BKFIL failed. See $log"
    }
}
function Read-BoardUntil([string]$Pattern,[int]$Seconds,[string]$Command=''){
    $serial=[System.IO.Ports.SerialPort]::new($Port,115200)
    try{
        $serial.Open()
        if($Command){$serial.Write("$Command`r`n")}
        $clock=[Diagnostics.Stopwatch]::StartNew()
        $reply=''
        while($clock.Elapsed.TotalSeconds -lt $Seconds){
            Start-Sleep -Milliseconds 100
            $reply+=$serial.ReadExisting()
            if($reply -match 'ASSET_NOR_VERIFY FAIL'){throw 'Image write failed. Check board log.'}
            if($reply -match $Pattern){return}
        }
        throw "No response matching $Pattern"
    }finally{
        $serial.Dispose()
        Add-Content -LiteralPath (Join-Path $PSScriptRoot 'board.log') -Value $reply
    }
}
Read-BoardUntil 'DASH_PAGE page=1 |STARRY_VERIFY PASS home=888c0895 bms=7d3e28ef' 6 'ap_cmd dash_page 1'
Invoke-ThemeDownload 'install'
Read-BoardUntil 'STARRY_VERIFY PASS home=888c0895 bms=7d3e28ef' 160
Invoke-ThemeDownload 'app'
Start-Sleep -Seconds 5
& (Join-Path $PSScriptRoot 'verify.ps1') -Port $Port
Write-Host 'Starry Night installed and verified.'
