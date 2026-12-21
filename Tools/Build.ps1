[CmdletBinding()]
param(
    [ValidateSet("Editor", "Game", "ProjectFiles", "Tests", "StartMap", "Frontier", "Play", "Realm")]
    [string] $Target = "Editor",
    [string] $EngineRoot,
    [string] $SdkRoot = $env:UE_SDKS_ROOT,
    [ValidateRange(1, 16)][int] $Jobs = 2
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root "EntireWorld.uproject"
$Version = (Get-Content -Raw -LiteralPath $Project | ConvertFrom-Json).EngineAssociation
if (!$EngineRoot) {
    $Key = "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$Version"
    $EngineRoot = (Get-ItemProperty -LiteralPath $Key -ErrorAction SilentlyContinue).InstalledDirectory
    if (!$EngineRoot) {
        $Builds = Get-ItemProperty -LiteralPath "HKCU:\Software\Epic Games\Unreal Engine\Builds" -ErrorAction SilentlyContinue
        $EngineRoot = $Builds.$Version
    }
    if (!$EngineRoot) { throw "Pass -EngineRoot pointing to UE_$Version." }
}
$Engine = Join-Path $EngineRoot "Engine"
$Installed = Get-Content -Raw -LiteralPath (Join-Path $Engine "Build/Build.version") | ConvertFrom-Json
if ("$($Installed.MajorVersion).$($Installed.MinorVersion)" -ne $Version) { throw "Expected UE $Version" }
$OldSDK = $env:UE_SDKS_ROOT
try {
    $LocalSDK = Join-Path $Root "Saved/Build/SDK.txt"
    if (!$SdkRoot -and (Test-Path -LiteralPath $LocalSDK)) {
        $SdkRoot = (Get-Content -Raw -LiteralPath $LocalSDK).Trim()
    }
    if ($SdkRoot) { $env:UE_SDKS_ROOT = (Resolve-Path -LiteralPath $SdkRoot).Path }
    if ($Target -eq "Realm") {
        $Editor = Join-Path $Engine "Binaries/Win64/UnrealEditor.exe"
        $Arguments = @('"' + $Project + '"')
        $Arguments += @('/Game/Levels/Frontier', '-game', '-EWRealm', '-d3d11', '-sm5', '-NoSplash', '-NoP4',
            '-NoLiveCoding', '-NoRestoreOpenAssets', '-windowed', '-ResX=1600', '-ResY=900', '-ForceRes',
            "-corelimit=$Jobs", '-ModelContextProtocolPort=18326', '-log=RealmPlay.log')
        Start-Process -FilePath $Editor -WorkingDirectory $Root -ArgumentList $Arguments -PassThru
    } elseif ($Target -eq "Play") {
        $Log = Join-Path $Root "Saved/Logs/EntireWorld-Play.log"
        $Editor = Join-Path $Engine "Binaries/Win64/UnrealEditor-Cmd.exe"
        & $Editor $Project /Game/Levels/StartMap -game -RenderOffscreen -d3d11 -sm5 -NoSound -NoSplash -unattended -NoP4 -NoLiveCoding -NoRestoreOpenAssets -ResX=640 -ResY=360 -NoAnalytics -NoAutoSave -NoSteam "-corelimit=$Jobs" -seconds=25 "-ExecCmds=t.MaxFPS 25" "-abslog=$Log"
        if ($LASTEXITCODE -ne 0) { throw "UE failed. See $Log" }
        $Text = Get-Content -Raw -LiteralPath $Log
        if ($Text -match ': Error:|Ensure condition failed|Failed to find object' -or
            $Text -notmatch 'LogWorld: Bringing World /Game/Levels/StartMap\.StartMap up for play' -or
            $Text -notmatch "LogLoad: Game class is 'BP_GameMode_C'" -or
            $Text -notmatch 'LogExit: Exiting\.') { throw "Runtime smoke test failed. See $Log" }
        Write-Output "StartMap play smoke passed"
    } elseif ($Target -in @("Tests", "StartMap", "Frontier")) {
        $Map = if ($Target -ne "Tests") { "/Game/Levels/$Target" } else { "/Engine/Maps/Entry" }
        $Log = Join-Path $Root "Saved/Logs/EntireWorld-$Target.log"
        $Editor = Join-Path $Engine "Binaries/Win64/UnrealEditor-Cmd.exe"
        $Suite = if ($Target -eq "StartMap") { "EntireWorld.Run+EntireWorld.Map" } elseif ($Target -eq "Frontier") { "EntireWorld.Map.Frontier" } else { "EntireWorld.Run" }
        & $Editor $Project $Map -unattended -nop4 -NoLiveCoding -nosound -NoSplash -NoRestoreOpenAssets -RenderOffscreen -d3d11 -sm5 -ResX=640 -ResY=360 "-corelimit=$Jobs" "-AbsLog=$Log" "-ExecCmds=Automation RunTests $Suite" "-TestExit=Automation Test Queue Empty" -seconds=300
        if ($LASTEXITCODE -ne 0) { throw "UE failed. See $Log" }
        $Text = Get-Content -Raw -LiteralPath $Log
        $Cases = Get-Content -Raw -LiteralPath (Join-Path $Root "Source/EntireWorld/Private/Verification/EWRunTests.cpp")
        if ($Target -eq "StartMap") {
            $Cases += Get-Content -Raw -LiteralPath (Join-Path $Root "Source/EntireWorld/Private/Verification/EWMapTests.cpp")
        }
        $FrontierCases = Get-Content -Raw -LiteralPath (Join-Path $Root "Source/EntireWorld/Private/Verification/EWFrontierTests.cpp")
        if ($Target -eq "StartMap") { $Cases += $FrontierCases }
        if ($Target -eq "Frontier") { $Cases = $FrontierCases }
        $Expected = [regex]::Matches($Cases, '"(EntireWorld\.(?:Run|Map)\.\w+)"')
        if (!$Expected.Count -or $Text -match 'Result=\{Fail|: Error:') { throw "Automation failed. See $Log" }
        foreach ($Case in $Expected) {
            $Name = $Case.Groups[1].Value
            if ($Text -notmatch ("Result=\{Success\}.*Path=\{" + [regex]::Escape($Name) + "\}")) {
                throw "Missing success for $Name. See $Log"
            }
        }
        if ($Target -ne "Tests" -and ($Text -notmatch ('Cmd: MAP LOAD FILE=".*Levels/' + $Target + '\.umap"') -or
            $Text -notmatch 'MapCheck: Map check complete: 0 Error\(s\), 0 Warning\(s\)')) {
            throw "$Target load or map check failed. See $Log"
        }
        if ($Target -in @("StartMap", "Frontier")) {
            & node (Join-Path $Root "Tools/check_frontier.mjs") $Log
            if ($LASTEXITCODE -ne 0) { throw "Frontier contract scenarios failed. See $Log" }
        }
        Write-Output "$($Expected.Count) tests passed on $Map"
    } else {
        $Build = Join-Path $Engine "Build/BatchFiles/Build.bat"
        if ($Target -eq "ProjectFiles") {
            & $Build -ProjectFiles "-Project=$Project" -Game -Rocket
        } else {
            $Name = if ($Target -eq "Editor") { "EntireWorldEditor" } else { "EntireWorld" }
            & $Build $Name Win64 Development "-Project=$Project" "-MaxParallelActions=$Jobs" -NoHotReloadFromIDE
        }
        if ($LASTEXITCODE -ne 0) { throw "UnrealBuildTool failed ($LASTEXITCODE)" }
    }
} finally {
    $env:UE_SDKS_ROOT = $OldSDK
}
