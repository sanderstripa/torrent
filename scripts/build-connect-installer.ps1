param(
 [Parameter(Mandatory=$true)][string]$PayloadPath,
 [Parameter(Mandatory=$true)][string]$Version,
 [Parameter(Mandatory=$true)][string]$OutFile,
 [string]$ExtensionPath,[string]$ExpectedExecutable,[string]$CoreRoot,[string]$Go='go',
 [switch]$TestUI
)
$ErrorActionPreference='Stop'
$repo=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if(!$CoreRoot){
 $localCore=Join-Path $repo 'installer-core'
 if(Test-Path (Join-Path $localCore 'build.ps1')){$CoreRoot=$localCore}
 else{
  $pin=Get-Content (Join-Path $repo 'installer-core.json') -Raw | ConvertFrom-Json
  if($pin.repository -ne 'sanderstripa/connect' -or $pin.commit -notmatch '^[a-f0-9]{40}$'){throw 'Invalid shared installer pin'}
  $checkout=Join-Path $repo '.connect-installer-source'
  if(!(Test-Path (Join-Path $checkout '.git'))){
   git init $checkout
   if($LASTEXITCODE){throw 'Core checkout initialization failed'}
   git -C $checkout remote add origin "https://github.com/$($pin.repository).git"
   if($LASTEXITCODE){throw 'Core remote setup failed'}
  }
  $current=git -C $checkout rev-parse HEAD 2>$null
  if($current -ne $pin.commit){
   if(git -C $checkout status --porcelain --untracked-files=no){throw 'Shared core has local source changes'}
   git -C $checkout fetch --depth 1 origin $pin.commit
   if($LASTEXITCODE){throw 'Pinned installer core fetch failed'}
   git -C $checkout checkout --detach $pin.commit
   if($LASTEXITCODE){throw 'Pinned installer core checkout failed'}
  }
  if((git -C $checkout rev-parse HEAD) -ne $pin.commit){throw 'Installer core revision mismatch'}
  $CoreRoot=Join-Path $checkout 'installer-core'
 }
}
$core=(Resolve-Path -LiteralPath $CoreRoot).Path
$sourceCommit=(git -C $repo rev-parse HEAD).Trim()
# Product inputs only: keep the pinned shared source unchanged after this build.
# Wails uses a PNG at runtime in addition to the PE/Explorer ICO resource.
$brandInputs=@(
 @{Source=(Join-Path $repo 'installer/assets/installer.ico');Target=(Join-Path $core 'products/torrent.ico')},
 @{Source=(Join-Path $repo 'assets/icon-preview.png');Target=(Join-Path $core 'core/web/assets/icon.png')}
)
$backups=@{}
$stylePath=Join-Path $core 'core/web/style.css'
try{
 # Scope Soulu colors and control states to this product; keep the shared
 # markup, scripts, adapter, assets and all layout rules unchanged.
 $backups[$stylePath]=[IO.File]::ReadAllBytes($stylePath)
 $theme=[IO.File]::ReadAllText((Join-Path $repo 'installer/soulu-theme.css'))
 [IO.File]::WriteAllText($stylePath,([Text.Encoding]::UTF8.GetString($backups[$stylePath])+"`n"+$theme),[Text.UTF8Encoding]::new($false))
 foreach($inputAsset in $brandInputs){
  $backups[$inputAsset.Target]=[IO.File]::ReadAllBytes($inputAsset.Target)
  [IO.File]::WriteAllBytes($inputAsset.Target,[IO.File]::ReadAllBytes($inputAsset.Source))
 }
 & (Join-Path $core 'build.ps1') -Product 'torrent' -PayloadPath $PayloadPath -Version $Version -OutFile $OutFile -ExtensionPath $ExtensionPath -ExpectedExecutable $ExpectedExecutable -ProductCommit $sourceCommit -Go $Go
 if($LASTEXITCODE){throw 'Shared installer build failed'}
 $metadata=Get-Content -LiteralPath "$OutFile.build.json" -Raw | ConvertFrom-Json
 $metadata | Add-Member -NotePropertyName productIconSHA256 -NotePropertyValue ((Get-FileHash (Join-Path $repo 'assets/app.ico') -Algorithm SHA256).Hash.ToLowerInvariant())
 $metadata | Add-Member -NotePropertyName installerIconSHA256 -NotePropertyValue ((Get-FileHash (Join-Path $repo 'installer/assets/installer.ico') -Algorithm SHA256).Hash.ToLowerInvariant())
 $metadata | Add-Member -NotePropertyName runtimeIconSHA256 -NotePropertyValue ((Get-FileHash (Join-Path $repo 'assets/icon-preview.png') -Algorithm SHA256).Hash.ToLowerInvariant())
 $metadata | Add-Member -NotePropertyName installerThemeSHA256 -NotePropertyValue ((Get-FileHash (Join-Path $repo 'installer/soulu-theme.css') -Algorithm SHA256).Hash.ToLowerInvariant())
 $metadata | ConvertTo-Json | Set-Content -LiteralPath "$OutFile.build.json" -Encoding utf8
 if($TestUI){& (Join-Path $core 'test-ui.ps1') -OutputDirectory (Join-Path ([IO.Path]::GetDirectoryName([IO.Path]::GetFullPath($OutFile))) 'installer-review')}
}finally{
 foreach($target in $backups.Keys){[IO.File]::WriteAllBytes($target,$backups[$target])}
}
