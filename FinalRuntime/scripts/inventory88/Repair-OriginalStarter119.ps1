param(
    [ValidatePattern('^[0-9]{6}$')][string]$PlayerId,
    [ValidatePattern('^[0-9]{2}$')][string]$ServerIndex,
    [ValidatePattern('^[A-Za-z0-9_]{1,32}$')][string]$Account,
    [switch]$TemplatesOnly,
    [Parameter(Mandatory=$true)][string]$BackupPath,
    [Parameter(Mandatory=$true)][ValidatePattern('^[A-Fa-f0-9]{64}$')][string]$BackupSha256,
    [Parameter(Mandatory=$true)][ValidateSet('Rehearse','Apply')][string]$Mode
)
$ErrorActionPreference='Stop'
if(($TemplatesOnly -and ($PlayerId -or $ServerIndex -or $Account)) -or (!$TemplatesOnly -and (!$PlayerId -or !$ServerIndex -or !$Account))){throw 'Specify TemplatesOnly or the exact player/server/account identity'}
$root='C:\Users\jenca\FlyffOriginalV5'
if([IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..')).TrimEnd('\') -ne $root){throw 'Wrong Original root'}
function Assert-Offline {
    if(@(Get-Process Neuz,AccountServer,Certifier,DatabaseServer,CoreServer,CacheServer,LoginServer,WorldServer,VoiceRelayServer,VoiceKeyTool,cl,link,MSBuild -ErrorAction SilentlyContinue).Count){throw 'Game or compiler process still active'}
    foreach($name in @('PendingSaves','PendingSavesV2')){
        $p=Join-Path $root "Server\Resource\$name"
        if(!(Test-Path -LiteralPath $p -PathType Container) -or @(Get-ChildItem -LiteralPath $p -Force).Count){throw 'Pending save journal is not empty'}
    }
}
Assert-Offline
$backup=[IO.Path]::GetFullPath($BackupPath)
if(!$backup.StartsWith((Join-Path $root 'Database\Backups\'),[StringComparison]::OrdinalIgnoreCase) -or !(Test-Path -LiteralPath $backup -PathType Leaf) -or (Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ne $BackupSha256){throw 'Verified preserved database backup required'}
$folder=Join-Path $root ('Build\Checks\starter119-'+$Mode.ToLower()+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'-'+([guid]::NewGuid().ToString('N').Substring(0,8)))
New-Item -ItemType Directory -Path $folder | Out-Null
Write-Output "EVIDENCE $folder"
$c=New-Object Data.SqlClient.SqlConnection('Server=lpc:localhost\CIFRAPORTDEV;Database=CHARACTER_01_DBF;Integrated Security=SSPI;Connect Timeout=5;Application Name=Original starter119 repair')
$tx=$null
function Query([string]$sql,[hashtable]$params=@{}){
    $q=$c.CreateCommand();$q.CommandTimeout=40;$q.Transaction=$tx;$q.CommandText=$sql
    try{
        foreach($k in $params.Keys){[void]$q.Parameters.AddWithValue('@'+$k,[string]$params[$k])}
        $r=$q.ExecuteReader();$rows=@()
        try{while($r.Read()){$v=[ordered]@{};for($i=0;$i -lt $r.FieldCount;$i++){$v[$r.GetName($i)]=$r.GetValue($i)};$rows+=[pscustomobject]$v}}
        finally{$r.Close()}
        return $rows
    }finally{$q.Dispose()}
}
function Execute([string]$sql,[hashtable]$params=@{}){
    $q=$c.CreateCommand();$q.CommandTimeout=60;$q.Transaction=$tx;$q.CommandText=$sql
    try{foreach($k in $params.Keys){[void]$q.Parameters.AddWithValue('@'+$k,[string]$params[$k])};return $q.ExecuteNonQuery()}finally{$q.Dispose()}
}
function Write-Json($path,$obj){[IO.File]::WriteAllText($path,($obj|ConvertTo-Json -Depth 12),[Text.UTF8Encoding]::new($false))}
function Snapshot {
    $rows=@(Query "SELECT 'template' AS kind,g_nSex AS [key],m_Inventory AS inventory,m_apIndex AS [index],m_dwObjIndex AS object_index,m_adwEquipment AS equipment FROM dbo.BASE_VALUE_TBL WITH (TABLOCKX,HOLDLOCK) ORDER BY g_nSex")
    if(!$TemplatesOnly){$rows+=@(Query "SELECT 'player' AS kind,c.m_idPlayer AS [key],c.m_szName AS name,c.account,c.serverindex,c.playerslot,c.m_nJob,c.m_nLevel,i.m_Inventory AS inventory,i.m_apIndex AS [index],i.m_dwObjIndex AS object_index,i.m_adwEquipment AS equipment,i.inventory_format_version FROM dbo.CHARACTER_TBL c WITH (HOLDLOCK) JOIN dbo.INVENTORY_TBL i WITH (TABLOCKX,HOLDLOCK) ON c.m_idPlayer=i.m_idPlayer AND c.serverindex=i.serverindex WHERE c.account=@account AND c.m_idPlayer=@id AND c.serverindex=@server AND c.isblock='F'" @{account=$Account;id=$PlayerId;server=$ServerIndex})}
    return $rows
}
function InventoryBaseline {
    return @(Query "SELECT m_idPlayer,serverindex,m_Inventory,m_apIndex,m_dwObjIndex,m_adwEquipment,inventory_format_version FROM dbo.INVENTORY_TBL ORDER BY serverindex,m_idPlayer")
}
try{
    $c.Open()
    $id=@(Query "SELECT DB_NAME() AS db,CONVERT(nvarchar(128),SERVERPROPERTY('InstanceName')) AS instance,CONVERT(nvarchar(4000),SERVERPROPERTY('InstanceDefaultBackupPath')) AS backup_dir")
    if($id.Count -ne 1 -or $id[0].db -cne 'CHARACTER_01_DBF' -or $id[0].instance -cne 'CIFRAPORTDEV'){throw 'Wrong database identity'}
    $sqlCopy=Join-Path $id[0].backup_dir ([IO.Path]::GetFileName($backup))
    if(!(Test-Path -LiteralPath $sqlCopy -PathType Leaf) -or (Get-FileHash -LiteralPath $sqlCopy -Algorithm SHA256).Hash -ne $BackupSha256){throw 'SQL backup copy does not match preserved backup'}
    $header=@(Query 'RESTORE HEADERONLY FROM DISK=@path' @{path=$sqlCopy})
    if($header.Count -ne 1 -or $header[0].DatabaseName -ne 'CHARACTER_01_DBF' -or $header[0].BackupType -ne 1 -or !$header[0].HasBackupChecksums -or $header[0].IsDamaged){throw 'Unexpected backup identity'}
    [void](Execute 'RESTORE VERIFYONLY FROM DISK=@path WITH CHECKSUM' @{path=$sqlCopy})
    Assert-Offline
    [void](Execute 'SET XACT_ABORT ON; SET ANSI_NULLS ON; SET QUOTED_IDENTIFIER OFF; SET LOCK_TIMEOUT 5000;')
    $tx=$c.BeginTransaction([Data.IsolationLevel]::Serializable)
    $rows=@(Snapshot);$before=@(InventoryBaseline)
    if($rows.Count -ne $(if($TemplatesOnly){2}else{3}) -or @($rows|Where-Object {$_.kind -eq 'player' -and $_.inventory_format_version -ne 3}).Count){throw 'Unexpected repair targets'}
    Write-Json (Join-Path $folder 'before.json') $rows
    $src=Join-Path $folder 'before.json';$dest=Join-Path $folder 'plan.json'
    & python -B (Join-Path $PSScriptRoot 'starter119.py') $src $dest
    if($LASTEXITCODE -ne 0){throw 'Lossless converter refused data'}
    $plan=Get-Content -LiteralPath $dest -Raw | ConvertFrom-Json
    $proc=@(Query "SELECT definition,uses_ansi_nulls,uses_quoted_identifier FROM sys.sql_modules WHERE object_id=OBJECT_ID(N'dbo.CHARACTER_STR',N'P')")
    if($proc.Count -ne 1 -or !$proc[0].uses_ansi_nulls -or $proc[0].uses_quoted_identifier){throw 'Unexpected CHARACTER_STR definition/settings'}
    $def=[string]$proc[0].definition
    $anchor="OR RIGHT([m_apIndex],1) <> '$'"
    $marker='STARTER119_CREATION_GUARD_V1'
    if($def.Contains($marker)){throw 'Starter guard already installed; no repeat mutation'}
    if([regex]::Matches($def,[regex]::Escape($anchor)).Count -ne 2 -or [regex]::Matches($def,'CREATE PROCEDURE \[dbo\]\.\[CHARACTER_STR\]').Count -ne 1){throw 'Creation guard anchor drift'}
    $guard="OR LEN([m_apIndex])-LEN(REPLACE([m_apIndex],'/',''))<>119 /* $marker */"+[Environment]::NewLine+"                OR LEN([m_dwObjIndex])-LEN(REPLACE([m_dwObjIndex],'/',''))<>119"+[Environment]::NewLine+"                OR LEN([m_adwEquipment])-LEN(REPLACE([m_adwEquipment],'/',''))<>31"+[Environment]::NewLine+"                "+$anchor
    $next=$def.Replace($anchor,$guard).Replace('CREATE PROCEDURE [dbo].[CHARACTER_STR]','ALTER PROCEDURE [dbo].[CHARACTER_STR]')
    [IO.File]::WriteAllText((Join-Path $folder 'character-str.before.sql'),$def,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllText((Join-Path $folder 'character-str.after.sql'),$next,[Text.UTF8Encoding]::new($false))
    foreach($p in $plan){
        $old=$p.before;$new=$p.after
        $params=@{key=$old.key;oi=$old.inventory;of=$old.index;or=$old.object_index;oe=$old.equipment;ni=$new.inventory;nf=$new.index;nr=$new.object_index;ne=$new.equipment}
        if($old.kind -eq 'template'){
            $count=Execute 'UPDATE dbo.BASE_VALUE_TBL SET m_Inventory=@ni,m_apIndex=@nf,m_dwObjIndex=@nr,m_adwEquipment=@ne WHERE g_nSex=@key AND m_Inventory=@oi AND m_apIndex=@of AND m_dwObjIndex=@or AND m_adwEquipment=@oe' $params
        }else{
            $params['server']=$ServerIndex;$params['account']=$Account
            $count=Execute "UPDATE i SET m_Inventory=@ni,m_apIndex=@nf,m_dwObjIndex=@nr,m_adwEquipment=@ne FROM dbo.INVENTORY_TBL i JOIN dbo.CHARACTER_TBL c ON i.m_idPlayer=c.m_idPlayer AND i.serverindex=c.serverindex WHERE i.m_idPlayer=@key AND i.serverindex=@server AND c.account=@account AND i.inventory_format_version=3 AND i.m_Inventory=@oi AND i.m_apIndex=@of AND i.m_dwObjIndex=@or AND i.m_adwEquipment=@oe" $params
        }
        if($count -ne 1){throw 'Repair row changed or identity not unique'}
    }
    $shape="m_Inventory IS NOT NULL AND m_apIndex IS NOT NULL AND m_dwObjIndex IS NOT NULL AND m_adwEquipment IS NOT NULL AND RIGHT(m_Inventory,1)='$' AND RIGHT(m_apIndex,1)='$' AND RIGHT(m_dwObjIndex,1)='$' AND RIGHT(m_adwEquipment,1)='$' AND LEN(m_apIndex)-LEN(REPLACE(m_apIndex,'/',''))=119 AND LEN(m_dwObjIndex)-LEN(REPLACE(m_dwObjIndex,'/',''))=119 AND LEN(m_adwEquipment)-LEN(REPLACE(m_adwEquipment,'/',''))=31 AND DATALENGTH(m_apIndex)<=499 AND DATALENGTH(m_dwObjIndex)<=511 AND DATALENGTH(m_adwEquipment)<=499"
    [void](Execute ("ALTER TABLE dbo.BASE_VALUE_TBL WITH CHECK ADD CONSTRAINT CK_ORIGINAL_STARTER119_V1 CHECK ("+$shape+" );"))
    [void](Execute ("ALTER TABLE dbo.INVENTORY_TBL WITH CHECK ADD CONSTRAINT CK_ORIGINAL_INVENTORY119_V1 CHECK (inventory_format_version IS NOT NULL AND inventory_format_version=3 AND "+$shape+" );"))
    [void](Execute $next)
    $after=@(Snapshot)
    for($i=0;$i -lt $plan.Count;$i++){
        $row=$after[$i];$want=$plan[$i].after
        foreach($k in $want.PSObject.Properties.Name){if([string]$row.$k -cne [string]$want.$k){throw "Row verification failed: $k"}}
    }
    $otherBefore=@($before|Where-Object {!($_.m_idPlayer.Trim() -eq $PlayerId -and $_.serverindex.Trim() -eq $ServerIndex)})
    $otherAfter=@((InventoryBaseline)|Where-Object {!($_.m_idPlayer.Trim() -eq $PlayerId -and $_.serverindex.Trim() -eq $ServerIndex)})
    if(($otherBefore|ConvertTo-Json -Compress -Depth 5) -cne ($otherAfter|ConvertTo-Json -Compress -Depth 5)){throw 'Unrelated inventory data changed'}
    $guards=@(Query "SELECT name,is_disabled,is_not_trusted FROM sys.check_constraints WHERE name IN ('CK_ORIGINAL_STARTER119_V1','CK_ORIGINAL_INVENTORY119_V1')")
    if($guards.Count -ne 2 -or @($guards|Where-Object {$_.is_disabled -or $_.is_not_trusted}).Count){throw 'Constraint verification failed'}
    $p=@(Query "SELECT definition,uses_ansi_nulls,uses_quoted_identifier FROM sys.sql_modules WHERE object_id=OBJECT_ID(N'dbo.CHARACTER_STR',N'P')")
    if($p.Count -ne 1 -or [regex]::Matches([string]$p[0].definition,$marker).Count -ne 2 -or !$p[0].uses_ansi_nulls -or $p[0].uses_quoted_identifier){throw 'Procedure guard verification failed'}
    Write-Json (Join-Path $folder 'after.json') $after
    Assert-Offline
    if($Mode -eq 'Rehearse'){$tx.Rollback();$tx=$null;Write-Output 'REHEARSAL VERIFIED AND ROLLED BACK'}else{$tx.Commit();$tx=$null;Write-Output 'STARTER119 REPAIR COMMITTED'}
    $report=[ordered]@{mode=$Mode;verified=$true;templates=2;characters=$(if($TemplatesOnly){0}else{1});unrelated_inventories=$otherBefore.Count;constraints=2;creation_guards=2;backup_sha256=$BackupSha256;name_preserved=$true;item_payloads_preserved=$true}
    Write-Json (Join-Path $folder 'report.json') $report
    $report|ConvertTo-Json -Compress
}catch{
    if($tx){try{$tx.Rollback()}catch{};$tx=$null}
    Write-Json (Join-Path $folder 'failure.json') @{error=$_.Exception.Message;mode=$Mode}
    throw
}finally{$c.Dispose()}
