$ErrorActionPreference='Stop'
$prefix='C:\msys64\ucrt64'
$bin=Join-Path $prefix 'bin'
$root=Split-Path -Parent $PSScriptRoot
$exe=Join-Path $root 'WeaponsOverload.exe'
$dest=Join-Path $root 'bin\Release'
$copy=New-Item -ItemType Directory -Path $dest -Force
$license=New-Item -ItemType Directory -Path (Join-Path $dest 'licenses') -Force
Copy-Item -LiteralPath $exe -Destination (Join-Path $dest 'Game_main.exe') -Force
$seen=@{}
function Copy-GameDependencies([string]$source) {
    $imports=& "$bin\objdump.exe" -p $source
    if($LASTEXITCODE){throw "Cannot inspect $source"}
    foreach($entry in $imports) {
        if ($entry -match 'DLL Name:\s+([A-Za-z0-9_+.\-]+\.dll)$') {
            $name=$Matches[1]
            if($seen.ContainsKey($name)){continue}
            $seen[$name]=$true
            $path=Join-Path $bin $name
            if(Test-Path -LiteralPath $path) {
                Copy-Item -LiteralPath $path -Destination $dest -Force
                Write-Output $name
                Copy-GameDependencies $path
            }
        }
    }
}
Copy-GameDependencies $exe
# Check the audio dependencies even if the build machine has MSYS2 on PATH.
foreach($name in 'allegro_audio-5.2.dll','libopenal-1.dll') {
    if(!(Test-Path -LiteralPath (Join-Path $dest $name))) {throw "Missing runtime $name"}
}
foreach($library in 'allegro','libgcc','libstdc++','gcc','libwinpthread','winpthreads','libpng','zlib','freetype','brotli','libjpeg-turbo','libwebp','bzip2','harfbuzz','graphite2','glib2','pcre2','libiconv','gettext-runtime','libtiff','xz','libdeflate','lz4','zstd','jbigkit','lerc','libffi','openal','libmysofa') {
    $doc=Join-Path "$prefix\share\licenses" $library
    if(Test-Path -LiteralPath $doc) {Copy-Item -LiteralPath $doc -Destination $license.FullName -Recurse -Force}
}
