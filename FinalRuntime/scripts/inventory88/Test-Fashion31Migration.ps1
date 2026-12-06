# Read-only preflight for the Original 88+26 -> 88+31 SQL cutover.
# Does not stop servers, change SQL rows, or write a backup.
param(
    [string]$Instance = 'lpc:localhost\CIFRAPORTDEV',
    [string]$Database = 'CHARACTER_01_DBF'
)
$ErrorActionPreference = 'Stop'
if ($Instance -cne 'lpc:localhost\CIFRAPORTDEV' -or $Database -cne 'CHARACTER_01_DBF') {
    throw 'This preflight is pinned to the Original character database.'
}
$connection = New-Object Data.SqlClient.SqlConnection(
    "Server=$Instance;Database=$Database;Integrated Security=SSPI;Connect Timeout=5;Application Name=Original fashion31 read-only preflight")
try {
    $connection.Open()
    $command = $connection.CreateCommand()
    $command.CommandText = "SELECT DB_NAME(), CONVERT(nvarchar(128),SERVERPROPERTY('InstanceName'))"
    $reader = $command.ExecuteReader()
    try {
        if (-not $reader.Read() -or $reader.GetString(0) -cne $Database -or
            $reader.GetString(1) -cne 'CIFRAPORTDEV') {
            throw 'The SQL connection did not reach the Original database and instance.'
        }
    } finally { $reader.Close() }

    $command.CommandText = @'
SELECT OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR',N'P')),
       (SELECT d.definition FROM sys.default_constraints AS d
        JOIN sys.columns AS c ON c.default_object_id=d.object_id
        WHERE d.parent_object_id=OBJECT_ID(N'dbo.INVENTORY_TBL')
          AND c.name=N'inventory_format_version'),
       CASE WHEN OBJECT_ID(N'dbo.INVENTORY_FASHION31_BACKUP',N'U') IS NULL
                 AND OBJECT_ID(N'dbo.INVENTORY_FASHION31_PROC_BACKUP',N'U') IS NULL
            THEN 1 ELSE 0 END
'@
    $reader = $command.ExecuteReader()
    try {
        if (-not $reader.Read() -or $reader.IsDBNull(0) -or $reader.IsDBNull(1)) {
            throw 'CHARACTER_STR or inventory version default is missing.'
        }
        $procedure = $reader.GetString(0)
        $default = $reader.GetString(1)
        $backupTablesAbsent = $reader.GetInt32(2) -eq 1
    } finally { $reader.Close() }
    if (-not $backupTablesAbsent) { throw 'Fashion migration backup table already exists; inspect before cutover.' }
    if ($procedure.Split(@('inventory_format_version=2'),[StringSplitOptions]::None).Length -ne 2 -or
        $procedure.Split(@('Inventory 88 row version required'),[StringSplitOptions]::None).Length -ne 2 -or
        $procedure.Split(@('CREATE PROCEDURE [dbo].[CHARACTER_STR]'),[StringSplitOptions]::None).Length -ne 2 -or
        $default.Replace('(','').Replace(')','').Trim() -cne '2') {
        throw 'Version 2 procedure or default drifted from the expected cutover input.'
    }

    $command.CommandText = @'
SELECT i.m_idPlayer, i.serverindex, c.m_szName, i.inventory_format_version,
       i.m_Inventory, i.m_apIndex, i.m_dwObjIndex, i.m_adwEquipment
FROM dbo.INVENTORY_TBL AS i
LEFT JOIN dbo.CHARACTER_TBL AS c ON c.m_idPlayer=i.m_idPlayer
ORDER BY i.m_idPlayer, i.serverindex
'@
    $reader = $command.ExecuteReader()
    $rows = New-Object System.Collections.Generic.List[object]
    try {
        while ($reader.Read()) {
            $name = if ($reader.IsDBNull(2)) { '(no character row)' } else { $reader.GetString(2) }
            $version = [int]$reader.GetValue(3)
            if ($version -ne 2) { throw "Mixed inventory version for $name : $version" }
            $inventory = $reader.GetString(4)
            $columns = @(
                @{name='m_apIndex'; value=$reader.GetString(5); old=114; next=119},
                @{name='m_dwObjIndex'; value=$reader.GetString(6); old=114; next=119},
                @{name='m_adwEquipment'; value=$reader.GetString(7); old=26; next=31}
            )
            foreach ($column in $columns) {
                $before = [string]$column.value
                $expected = '^(-?\d+/){' + $column.old + '}\$$'
                if ($before -cnotmatch $expected) {
                    throw "Malformed $($column.name) for $name; expected $($column.old) integer slots."
                }
                $after = $before.Substring(0,$before.Length-1) + '-1/-1/-1/-1/-1/$'
                if ($after.Length -gt 500 -or
                    -not $after.StartsWith($before.Substring(0,$before.Length-1),[StringComparison]::Ordinal) -or
                    $after -cnotmatch ('^(-?\d+/){' + $column.next + '}\$$')) {
                    throw "The proposed $($column.name) expansion is invalid for $name."
                }
            }
            $rows.Add([pscustomobject]@{
                PlayerId=$reader.GetString(0).Trim(); ServerIndex=$reader.GetValue(1)
                Character=$name; Version=$version; BagSlots=88; EquipmentSlots=26
                NewEquipmentSlots=31; InventoryBytes=[Text.Encoding]::ASCII.GetByteCount($inventory)
                ExistingDataPreserved=$true
            })
        }
    } finally { $reader.Close() }
    if ($rows.Count -eq 0) { throw 'No Original inventory rows were found.' }
    $rows | Format-Table -AutoSize
    Write-Output "PASS: $($rows.Count) Original rows are valid 88+26 inputs; proposed 88+31 expansion preserves every existing value. Procedure/default are version 2; migration backups are absent. No SQL was changed."
} finally { $connection.Dispose() }
