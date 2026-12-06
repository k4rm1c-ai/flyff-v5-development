param([ValidatePattern('^[a-z0-9_]+$')][string]$Label = 'before_fashion31_expbox')
$ErrorActionPreference = 'Stop'
$root = 'C:\Users\jenca\FlyffOriginalV5'
if (@(Get-CimInstance Win32_Process | Where-Object { $_.Name -match '^(Neuz|WorldServer|DatabaseServer|LoginServer|CacheServer|CoreServer|Certifier|AccountServer)\.exe$' }).Count) {
    throw 'Stop the Original game programs before the cutover backup.'
}
$connection = New-Object Data.SqlClient.SqlConnection('Server=lpc:localhost\CIFRAPORTDEV;Database=CHARACTER_01_DBF;Integrated Security=SSPI;Connect Timeout=10;Application Name=Original fashion31 EXP cutover backup')
try {
    $connection.Open()
    $command = $connection.CreateCommand()
    $command.CommandTimeout = 300
    $command.CommandText = "SELECT DB_NAME(),CONVERT(nvarchar(128),SERVERPROPERTY('InstanceName')),CONVERT(nvarchar(4000),SERVERPROPERTY('InstanceDefaultBackupPath'))"
    $reader = $command.ExecuteReader()
    try {
        if (-not $reader.Read() -or $reader.GetString(0) -cne 'CHARACTER_01_DBF' -or $reader.GetString(1) -cne 'CIFRAPORTDEV') { throw 'Wrong SQL database or instance.' }
        $sqlDir = $reader.GetString(2)
    } finally { $reader.Close() }
    $name = 'CHARACTER_01_DBF_' + $Label + '_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.bak'
    $sqlPath = Join-Path $sqlDir $name
    $preservedPath = Join-Path (Join-Path $root 'Database\Backups') $name
    if ((Test-Path -LiteralPath $sqlPath) -or (Test-Path -LiteralPath $preservedPath)) { throw 'Backup path already exists.' }
    [void]$command.Parameters.Add('@path',[Data.SqlDbType]::NVarChar,4000)
    $command.Parameters['@path'].Value = $sqlPath
    $command.CommandText = 'BACKUP DATABASE [CHARACTER_01_DBF] TO DISK=@path WITH COPY_ONLY,CHECKSUM,INIT; RESTORE VERIFYONLY FROM DISK=@path WITH CHECKSUM'
    [void]$command.ExecuteNonQuery()
    Copy-Item -LiteralPath $sqlPath -Destination $preservedPath -ErrorAction Stop
    $sourceHash = (Get-FileHash -LiteralPath $sqlPath -Algorithm SHA256).Hash
    $copyHash = (Get-FileHash -LiteralPath $preservedPath -Algorithm SHA256).Hash
    if ($sourceHash -cne $copyHash -or (Get-Item -LiteralPath $preservedPath).Length -le 0) { throw 'Verified backup copy mismatch.' }
    [pscustomobject]@{ SqlPath=$sqlPath; PreservedPath=$preservedPath; SHA256=$copyHash; Bytes=(Get-Item -LiteralPath $preservedPath).Length }
} finally { $connection.Dispose() }
