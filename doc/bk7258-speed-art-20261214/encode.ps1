param([string]$FFmpeg='ffmpeg')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 $inputOptions=@('-hide_banner','-loglevel','error','-y','-f','mjpeg','-framerate','24','-i','frames.mjpg')
 foreach($item in @(@('dial',0),@('sky',360))){
  $name=$item[0]
  $crop="crop=1080:360:0:$($item[1])"
  & $FFmpeg @inputOptions -vf $crop -c:v libx264 -crf 15 -pix_fmt yuv420p -movflags +faststart "$name.mp4"
  if($LASTEXITCODE){throw 'MP4 export failed'}
  $filters="[0:v]$crop,scale=900:300:flags=lanczos,fps=15[base];[1:v]split=3[l][m][r];[base][l]overlay=113:247:format=rgb[a1];[a1][m]overlay=413:247:format=rgb[a2];[a2][r]overlay=713:247:format=rgb,split[a][b];[a]palettegen=stats_mode=full:reserve_transparent=0[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle"
  & $FFmpeg @inputOptions -i ../../code/tools/theme_compiler/ndsl95.png -filter_complex_threads 1 -filter_complex $filters -loop 0 "$name.gif"
  if($LASTEXITCODE){throw 'GIF export failed'}
  foreach($ext in 'mp4','gif'){
   & $FFmpeg -hide_banner -loglevel error -xerror -i "$name.$ext" -f null -
   if($LASTEXITCODE){throw 'Playback error'}
  }
  & $FFmpeg -hide_banner -loglevel error -y -i "$name.mp4" -vf "select='eq(n,0)+eq(n,60)+eq(n,120)+eq(n,180)+eq(n,239)',scale=720:240,tile=1x5" -frames:v 1 "$name-samples.png"
 }
} finally { Pop-Location }
