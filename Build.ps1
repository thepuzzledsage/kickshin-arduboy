$ErrorActionPreference='Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
$revision='R041'
python Ticker/pack.py
if($LASTEXITCODE){throw "Ticker packing failed"}
python Mockups/pack_graphics.py
if($LASTEXITCODE){throw "Graphics packing failed"}
$tag='Cruise'
$path="build\$tag"
New-Item -ItemType Directory -Force $path | Out-Null
$opts=@('c++','-target','wasm32-freestanding','-Oz','-nostdlib','-Wl,--no-entry')
zig @opts '-Wl,--export=test' test.cpp -o "$path\test.wasm"
if($LASTEXITCODE){throw 'Test compilation failed'}
node -e "WebAssembly.instantiate(require('fs').readFileSync('build/$tag/test.wasm')).then(({instance:i})=>{console.log('$tag test exit',process.exitCode=i.exports.test())})"
if($LASTEXITCODE){throw 'Gameplay test failed'}
# Size settings measured on the Leonardo AVR toolchain. Keep the same
# options at compile time and during link-time optimization.
$sizeFlags='-mcall-prologues -fno-inline-functions-called-once -fno-tree-scev-cprop -fno-tree-dominator-opts -fno-move-loop-invariants -fno-gcse -fno-tree-loop-optimize -fno-guess-branch-probability -fno-tree-fre'
$oldCache=$env:ARDUINO_BUILD_CACHE_PATH
try {
$env:ARDUINO_BUILD_CACHE_PATH="$pwd\build\cache-$([guid]::NewGuid())"
arduino-cli compile --fqbn arduino:avr:leonardo --build-property "compiler.cpp.extra_flags=$sizeFlags" --build-property "compiler.c.elf.extra_flags=-Wl,--relax $sizeFlags" --output-dir $path Kickshin
if($LASTEXITCODE){throw 'AVR build failed'}
} finally {$env:ARDUINO_BUILD_CACHE_PATH=$oldCache}
zig @opts '-Wl,--export=frame' '-Wl,--export=screen' '-Wl,--export=soundEvent' preview.cpp -o "$path\game.wasm"
if($LASTEXITCODE){throw 'Web build failed'}
$tip='Cruise keeps rolling after a fall. Five Hearts gives you five chances per run. Best runs last for this session.'
$html=(Get-Content preview.template.html -Raw).Replace('VARIANT',"CRUISE $revision").Replace('<title>Kickshin Skateboarding</title>',"<title>Kickshin Cruise $revision</title>").Replace('RECOVERY_TEXT',$tip).Replace('WASMBYTES',[Convert]::ToBase64String([IO.File]::ReadAllBytes("$pwd\$path\game.wasm")))
$html | Set-Content "$path\Play.html" -Encoding ascii
Copy-Item "$path\Kickshin.ino.hex" "$path\Kickshin.hex"
} finally {Pop-Location}
