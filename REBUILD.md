# Build and relink Kickshin Skateboarding

Use a clean Windows x64 directory and PowerShell. Extract Kickshin-source.zip and Kickshin-library-sources.zip side by side. The two folders are Kickshin and Libraries. Install Python 3.13, Node.js, Zig 0.13.0 and Arduino CLI 1.6.1. Put python, node, zig and arduino-cli on PATH.

Use an isolated Arduino data directory to avoid changing any other installation. From inside the extracted Kickshin folder run

~~~powershell
$env:ARDUINO_DIRECTORIES_DATA="$pwd\build\data"
$env:ARDUINO_DIRECTORIES_USER="$pwd\build\user"
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
New-Item -ItemType Directory -Force "$env:ARDUINO_DIRECTORIES_USER\libraries" | Out-Null
Copy-Item ..\Libraries\Arduboy2 "$env:ARDUINO_DIRECTORIES_USER\libraries" -Recurse -Force
Copy-Item ..\Libraries\arduino\avr\* "$env:ARDUINO_DIRECTORIES_DATA\packages\arduino\hardware\avr\1.8.8" -Recurse -Force
.\Build.ps1
Get-FileHash build\Cruise\Kickshin.hex
~~~

The target is arduino:avr:leonardo with AVR GCC 7.3.0-atmel3.6.1-arduino7. The build invokes python for both asset packers and Zig and Node for the tests before compiling. It does not upload anything. Open build\Cruise\Play.html locally to play. To repeat just the compiled tests run

~~~powershell
node -e "WebAssembly.instantiate(require('fs').readFileSync('build/Cruise/test.wasm')).then(({instance})=>{process.exitCode=instance.exports.test()})"
~~~

To relink, edit the isolated copies of the Arduino core, Leonardo variant, EEPROM or Arduboy2 library and rerun Build.ps1. Each build uses a fresh Arduino cache. The build uses the R041 size flags for compilation and linking. Use compatible library interfaces. The original HEX SHA-256 is d275edc503cf2afd15beeb85fae151e33d8dbd528c42b734a90da3baeaa8e564. Changes may produce a different hash.
