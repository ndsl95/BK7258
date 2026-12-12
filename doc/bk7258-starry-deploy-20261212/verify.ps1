param([string]$Port='COM14')
$ErrorActionPreference='Stop'
$uart=[System.IO.Ports.SerialPort]::new($Port,115200)
$log=Join-Path $PSScriptRoot 'verify-serial.log'
function Invoke-DashboardCommand([string]$Command,[int]$WaitMs){
    $uart.Write("$Command`r`n")
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $reply=''
    while($clock.ElapsedMilliseconds -lt $WaitMs){
        Start-Sleep -Milliseconds 40
        $reply+=$uart.ReadExisting()
    }
    Add-Content -LiteralPath $log -Value $reply -Encoding utf8
    if ($reply -match 'DISPLAY ap_core=|PIPE n=|QPROBE n=') {
        throw "Unexpected periodic display report. See $log"
    }
    if ($reply -match 'PREFETCH_FAIL|ASSET_NOR_VERIFY FAIL|Exception dump|assert failed|hardfault|panic:') {
        throw "Board error after $Command. See $log"
    }
    return $reply
}
try {
    $uart.Open()
    $uart.DiscardInBuffer()
    $boot=Invoke-DashboardCommand 'reboot' 4800
    foreach($message in @('DASH_THEME starry pages=6 icons=controller,bms lamps=overlay gear=text','FONT_PREFETCH_READY bitmaps=5 bytes=65920 crc32=5a1099b5','HYPERX_PREFETCH_READY images=12 bytes=543520 crc32=888c0895','BMS_PREFETCH_READY bytes=130624 crc32=7d3e28ef','BMS_PREFETCH_START home_frames_sent=','READY A=P19 B=P18 SW=P43','ANT client ready','FD client ready')){
        if (!$boot.Contains($message)) {throw "Missing boot indication: $message. See $log"}
        Write-Host "PASS $message"
    }
    $before=Invoke-DashboardCommand 'ap_cmd dash_frames' 500
    if ($before -notmatch 'DASH_FRAMES sent=(\d+) perf_monitor=0') {throw "Check performance monitor: $log"}
    $initial=[uint32]$Matches[1]
    $slides = @()
    foreach($direction in @('next','prev')){
        $pages = if($direction -eq 'next'){2,3,4,5,6,1}else{6,5,4,3,2,1}
        foreach($page in $pages){
            $reply=Invoke-DashboardCommand "ap_cmd dash_wheel $direction" 760
            if($reply -notmatch "DASH_SLIDE_START page=$page .*source=wheel path=cache" -or
                $reply -notmatch "DASH_SLIDE_DONE page=$page .*elapsed_ms=(\d+) frames=(\d+)"){
                throw "Missing $direction slide to $page. See $log"
            }
            $slides+=[pscustomobject]@{direction=$direction;page=$page;ms=[int]$Matches[1];frames=[int]$Matches[2]}
            Write-Host "PASS $direction -> $page $($Matches[1]) ms $($Matches[2]) frames"
        }
    }
    $slides | ConvertTo-Json | Set-Content (Join-Path $PSScriptRoot 'slides.json') -Encoding utf8
    $end=Invoke-DashboardCommand 'ap_cmd dash_page 1' 2350
    $after=Invoke-DashboardCommand 'ap_cmd dash_frames' 500
    if($end -notmatch 'DASH_PAGE page=1 ' -or $after -notmatch 'DASH_FRAMES sent=(\d+) perf_monitor=0' -or [uint32]$Matches[1] -le $initial){
        throw "Check final display log: $log"
    }
    Write-Host "PASS monitor off, no periodic display reports, frames $initial -> $($Matches[1])"
} finally {
    $uart.Dispose()
}
