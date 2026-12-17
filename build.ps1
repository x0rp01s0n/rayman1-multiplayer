# Builds the game from source on Windows: fetches the pinned Rayverse revision, applies the
# co-op patch and overlay, and compiles it to .build\bin\rayman1-coop.exe. Extra arguments go to CMake.
$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$build = if ($env:BUILD_DIR) { $env:BUILD_DIR } else { Join-Path $root ".build" }
$pin = @{}
Get-Content (Join-Path $root "upstream.env") | ForEach-Object { $k, $v = $_ -split "=", 2; $pin[$k] = $v }

function Run { & $args[0] $args[1..($args.Count - 1)]; if ($LASTEXITCODE) { throw "$($args[0]) failed" } }

$upstream = Join-Path $build "upstream"
if (-not (Test-Path (Join-Path $upstream ".git"))) { Run git init -q $upstream }
& git -C $upstream rev-parse --quiet --verify "$($pin.RAYVERSE_COMMIT)^{commit}" | Out-Null
if ($LASTEXITCODE) { Run git -C $upstream fetch -q --depth 1 $pin.RAYVERSE_URL $pin.RAYVERSE_COMMIT }

$engine = Join-Path $build "engine"
if (Test-Path $engine) { Remove-Item -Recurse -Force $engine }
New-Item -ItemType Directory -Force $engine | Out-Null
$archive = Join-Path $build "upstream.tar"
Run git -c core.autocrlf=false -C $upstream archive -o $archive $pin.RAYVERSE_COMMIT src LICENSE
Run tar -xf $archive -C $engine
Remove-Item $archive
Run git -C $engine "--git-dir=$upstream\.git" "--work-tree=$engine" apply (Join-Path $root "patches\coop.patch")
Copy-Item -Recurse -Force (Join-Path $root "overlay\*") $engine

Run cmake -S $engine -B (Join-Path $build "cmake") @args
Run cmake --build (Join-Path $build "cmake") --config Release --parallel
Write-Host "built $build\bin\rayman1-coop.exe"
