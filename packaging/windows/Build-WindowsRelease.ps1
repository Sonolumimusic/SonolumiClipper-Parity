$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path "$PSScriptRoot\..\..").Path
$art = "$repo\build-rel\SonolumiClipper_artefacts\Release"
if (-not (Test-Path "$art\VST3\Sonolumi Clipper.vst3") -or -not (Test-Path "$art\Standalone\Sonolumi Clipper.exe")) {
  cmake -S $repo -B "$repo\build-rel" -DSONOLUMI_AUTO_INSTALL=OFF -DSONOLUMI_ENABLE_LINK=OFF
  cmake --build "$repo\build-rel" --config Release --target SonolumiClipper_VST3 SonolumiClipper_Standalone --parallel
}
New-Item -ItemType Directory -Force -Path "$repo\dist" | Out-Null
$stage = "$repo\dist\_win_stage"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path "$stage\Manual & Docs" | Out-Null
Copy-Item "$art\VST3\Sonolumi Clipper.vst3" "$stage\" -Recurse -Force
Copy-Item "$art\Standalone\Sonolumi Clipper.exe" "$stage\" -Force
Copy-Item "$repo\docs\Sonolumi-Clipper-Manual.pdf" "$stage\Manual & Docs\" -Force
Copy-Item "$repo\packaging\docs\*.txt" "$stage\Manual & Docs\" -Force
$zipPath = "$repo\dist\Sonolumi-Clipper-1.0.0-PreRelease-Windows.zip"
if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
Compress-Archive -Path "$stage\*" -DestinationPath $zipPath -CompressionLevel Optimal
Remove-Item $stage -Recurse -Force
$iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe","${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe","$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw "ISCC.exe (Inno Setup 6) not found!" }
& $iscc "$PSScriptRoot\SonolumiClipper.iss"
Get-ChildItem "$repo\dist\Sonolumi-Clipper-1.0.0-*" | ForEach-Object { "{0:N2} MB  {1}" -f ($_.Length/1MB), $_.FullName }