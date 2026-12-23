<#
.SYNOPSIS
Compila o alvo BalduboxEditor com o UnrealBuildTool da UE 5.9.
#>
param(
	[string] $Project = (Join-Path $PSScriptRoot '..\Baldubox.uproject'),
	[string] $Configuration = 'Development',
	[string] $Platform = 'Win64',
	[string] $BuildBat = 'A:\Epic UE 5\UE_5.9\Engine\Build\BatchFiles\Build.bat'
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path $BuildBat)) { throw "Build.bat não encontrado: $BuildBat" }

& $BuildBat BalduboxEditor $Platform $Configuration "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "Falha no build do editor (exit $LASTEXITCODE)." }

Write-Host 'BalduboxEditor: build concluído.'
