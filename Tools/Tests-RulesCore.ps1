<#
.SYNOPSIS
Configura, compila e executa a suíte de testes do RulesCore (sem Unreal Engine).
#>
param(
	[string] $Source = (Join-Path $PSScriptRoot '..\Tests\RulesCore'),
	[string] $Build = (Join-Path $PSScriptRoot '..\build-rulescore'),
	[string] $Configuration = 'Release',
	[string] $CMake = 'C:\Program Files\CMake\bin\cmake.exe',
	[string] $CTest = 'C:\Program Files\CMake\bin\ctest.exe'
)

$ErrorActionPreference = 'Stop'

& $CMake -S $Source -B $Build
if ($LASTEXITCODE -ne 0) { throw "Falha na configuração do CMake (exit $LASTEXITCODE)." }

& $CMake --build $Build --config $Configuration
if ($LASTEXITCODE -ne 0) { throw "Falha no build do RulesCore (exit $LASTEXITCODE)." }

& $CTest --test-dir $Build -C $Configuration --output-on-failure
if ($LASTEXITCODE -ne 0) { throw "Falha nos testes do RulesCore (exit $LASTEXITCODE)." }

Write-Host 'RulesCore: todos os testes passaram.'
