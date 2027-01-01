$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$deps = "$PSScriptRoot\.deps"
if (Test-Path "$deps\6.2.1\sdk\VERSION") { $deps = "$deps\6.2.1" }
if (-not $env:GEODE_SDK) { $env:GEODE_SDK = "$deps\sdk" }
if (-not $env:GEODE_BINDINGS_REPO_PATH) { $env:GEODE_BINDINGS_REPO_PATH = "$deps\bindings" }
if (!(Test-Path "$env:GEODE_SDK\bin\6.2.1\Geode.lib")) { throw "Geode SDK 6.2.1 with Geode.lib is required" }
if (!(Test-Path "$env:GEODE_BINDINGS_REPO_PATH\bindings\2.2091")) { throw "Geode bindings a5dce6f are required" }
cmake -S . -B build/native-win -A x64 -DGEODE_DISABLE_CLI_CALLS=ON
if ($LASTEXITCODE) { throw "CMake configuration failed" }
cmake --build build/native-win --config Release --parallel 4
if ($LASTEXITCODE) { throw "Build failed" }
& .\build\native-win\Release\text-test.exe
if ($LASTEXITCODE) { throw "Text tests failed" }
& .\build\native-win\Release\font-test.exe
if ($LASTEXITCODE) { throw "Font tests failed" }
Compress-Archive -Path mod.json,about.md,changelog.md,LICENSE.txt,logo.png,include,build/native-win/Release/ytlaw80.korean_text.dll -DestinationPath build/native-win/ytlaw80.korean_text.zip -Force
Move-Item build/native-win/ytlaw80.korean_text.zip build/native-win/ytlaw80.korean_text.geode -Force
