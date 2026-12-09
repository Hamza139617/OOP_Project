$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    throw 'Install the Visual Studio Desktop development with C++ workload to build this solution.'
}
$msbuild = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\Current\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) {
    throw 'MSBuild with the Visual C++ x64 toolchain was not found.'
}

$solution = Join-Path $PSScriptRoot '..\OOP_Project.slnx'
& $msbuild $solution /m:1 /nr:false /nologo /verbosity:minimal /p:Configuration=Debug /p:Platform=x64
exit $LASTEXITCODE
