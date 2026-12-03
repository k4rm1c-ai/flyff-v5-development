# Convert one restored QA character database from 42+26 to 88+26 slots.
# The live Original database is deliberately not an accepted target here.
param([Parameter(Mandatory=$true)][string]$DatabaseName)
$ErrorActionPreference = 'Stop'
if ($DatabaseName -notmatch '^INV88_QA_[A-Z0-9_]+$') {
    throw 'Only an independently restored INV88_QA_ database is accepted.'
}
$oldBag = 42; $newBag = 88; $equipment = 26
$oldTotal = $oldBag + $equipment; $newTotal = $newBag + $equipment
function Parse-Vector([string]$raw, [int]$expected) {
    if (-not $raw.EndsWith('$')) { throw 'Missing vector terminator.' }
    $body = $raw.Substring(0, $raw.Length - 1).TrimEnd('/')
    $tokens = @($body.Split('/'))
    if ($tokens.Count -ne $expected) { throw "Expected $expected vector entries, got $($tokens.Count)." }
    $out = New-Object 'System.Collections.Generic.List[int]'
    foreach ($token in $tokens) {
        [int]$value = 0
        if (-not [int]::TryParse($token, [ref]$value) -or $value -lt -1 -or $value -ge $oldTotal) {
            throw "Invalid legacy slot reference: $token"
        }
        $out.Add($value)
    }
    return ,$out.ToArray()
}
function Map-Slot([int]$value) {
    if ($value -eq -1) { return -1 }
    if ($value -lt 0 -or $value -ge $oldTotal) { throw "Invalid legacy slot $value" }
    if ($value -lt $oldBag) { return $value }
    return $value + ($newBag - $oldBag)
}
function Encode-Vector([int[]]$values) { return (($values -join '/') + '/$') }
function Convert-Row([string]$items, [string]$index, [string]$objectIndex) {
    $oldIndex = Parse-Vector $index $oldTotal
    $oldObject = Parse-Vector $objectIndex $oldTotal
    [int[]]$newIndex = New-Object int[] $newTotal
    [int[]]$newObject = New-Object int[] $newTotal
    for ($i = 0; $i -lt $newTotal; $i++) {
        $newIndex[$i] = if ($i -lt $newBag) { $i } else { -1 }
        $newObject[$i] = if ($i -lt $newBag) { $i } else { -1 }
    }
    for ($i = 0; $i -lt $oldTotal; $i++) {
        $slot = Map-Slot $i
        $newIndex[$slot] = Map-Slot $oldIndex[$i]
        $newObject[$slot] = Map-Slot $oldObject[$i]
    }
    if (-not $items.EndsWith('$')) { throw 'Missing item terminator.' }
    $body = $items.Substring(0, $items.Length-1).TrimEnd('/')
    $newRows = New-Object 'System.Collections.Generic.List[string]'
    $seen = New-Object 'System.Collections.Generic.HashSet[int]'
    if ($body.Length -gt 0) {
        foreach ($row in $body.Split('/')) {
            $comma = $row.IndexOf(',')
            if ($comma -le 0) { throw 'Malformed item row.' }
            [int]$oldSlot = 0
            if (-not [int]::TryParse($row.Substring(0,$comma), [ref]$oldSlot)) { throw 'Invalid item slot.' }
            $newSlot = Map-Slot $oldSlot
            if (-not $seen.Add($newSlot)) { throw "Duplicate item slot $oldSlot" }
            $newRows.Add("$newSlot,$($row.Substring($comma+1))")
        }
    }
    $newItems = if ($newRows.Count) { ($newRows -join '/') + '/$' } else { '$' }
    $newIndexText = Encode-Vector $newIndex
    $newObjectText = Encode-Vector $newObject
    if ($newItems.Length -gt 32767 -or $newIndexText.Length -ge 500 -or $newObjectText.Length -ge 512) {
        throw 'Converted row exceeds the planned Original bounds.'
    }
    return @{items=$newItems; index=$newIndexText; objectIndex=$newObjectText}
}

$connection = New-Object System.Data.SqlClient.SqlConnection("Server=lpc:localhost\CIFRAPORTDEV;Database=$DatabaseName;Integrated Security=SSPI;Connect Timeout=10;Application Name=Inventory88 restored QA migration")
$connection.Open()
$transaction = $connection.BeginTransaction()
try {
    $command = $connection.CreateCommand(); $command.Transaction = $transaction
    $command.CommandText = "IF DB_NAME() <> N'$DatabaseName' THROW 53001,'Wrong inventory migration target',1; IF COL_LENGTH('dbo.INVENTORY_TBL','inventory_format_version') IS NOT NULL THROW 53002,'Inventory already versioned',1; IF OBJECT_ID('dbo.INVENTORY_V1_BACKUP_88','U') IS NOT NULL THROW 53003,'Inventory backup already exists',1"
    [void]$command.ExecuteNonQuery()
    $command.CommandText = 'SELECT m_idPlayer,serverindex,m_Inventory,m_apIndex,m_dwObjIndex FROM dbo.INVENTORY_TBL WITH (TABLOCKX,HOLDLOCK) ORDER BY m_idPlayer'
    $reader = $command.ExecuteReader()
    $rows = New-Object 'System.Collections.Generic.List[object]'
    while ($reader.Read()) {
        $rows.Add(@{id=$reader.GetString(0); server=$reader.GetString(1); items=$reader.GetString(2); index=$reader.GetString(3); objectIndex=$reader.GetString(4)})
    }
    $reader.Close()
    $converted = New-Object 'System.Collections.Generic.List[object]'
    foreach ($row in $rows) {
        $value = Convert-Row $row.items $row.index $row.objectIndex
        $converted.Add(@{id=$row.id;server=$row.server;value=$value})
    }
    $command.CommandText = 'SELECT m_idPlayer,serverindex,m_Inventory,m_apIndex,m_dwObjIndex,m_adwEquipment INTO dbo.INVENTORY_V1_BACKUP_88 FROM dbo.INVENTORY_TBL; ALTER TABLE dbo.INVENTORY_TBL ADD inventory_format_version tinyint NOT NULL CONSTRAINT DF_INVENTORY_FORMAT_VERSION DEFAULT (1)'
    [void]$command.ExecuteNonQuery()
    $update = $connection.CreateCommand(); $update.Transaction = $transaction
    $update.CommandText = 'UPDATE dbo.INVENTORY_TBL SET m_Inventory=@items,m_apIndex=@idx,m_dwObjIndex=@obj,inventory_format_version=2 WHERE m_idPlayer=@id AND serverindex=@server AND inventory_format_version=1'
    [void]$update.Parameters.Add('@items',[Data.SqlDbType]::VarChar,-1)
    [void]$update.Parameters.Add('@idx',[Data.SqlDbType]::VarChar,500)
    [void]$update.Parameters.Add('@obj',[Data.SqlDbType]::VarChar,512)
    [void]$update.Parameters.Add('@id',[Data.SqlDbType]::VarChar,16)
    [void]$update.Parameters.Add('@server',[Data.SqlDbType]::VarChar,8)
    foreach ($entry in $converted) {
        $update.Parameters['@items'].Value = $entry.value.items
        $update.Parameters['@idx'].Value = $entry.value.index
        $update.Parameters['@obj'].Value = $entry.value.objectIndex
        $update.Parameters['@id'].Value = $entry.id
        $update.Parameters['@server'].Value = $entry.server
        if ($update.ExecuteNonQuery() -ne 1) { throw "Inventory row changed during migration: $($entry.id)" }
    }
    $command.CommandText = 'SELECT COUNT(*) FROM dbo.INVENTORY_TBL WHERE inventory_format_version=2'
    if ([int]$command.ExecuteScalar() -ne $rows.Count) { throw 'Migrated row count mismatch.' }
    $transaction.Commit()
    Write-Output "Migrated $($rows.Count) inventory rows in restored QA database $DatabaseName; V1 row snapshot retained in dbo.INVENTORY_V1_BACKUP_88."
} catch {
    try { $transaction.Rollback() } catch {}
    throw
} finally { $connection.Dispose() }
