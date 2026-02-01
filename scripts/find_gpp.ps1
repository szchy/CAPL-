$drives = Get-PSDrive -PSProvider FileSystem
foreach ($drive in $drives) {
    $path = $drive.Root
    Write-Host "Searching in $path ..."
    try {
        $files = Get-ChildItem -Path $path -Filter "g++.exe" -Recurse -ErrorAction SilentlyContinue -Force | Select-Object -First 1
        if ($files) {
            Write-Host "FOUND: $($files.FullName)"
            exit 0
        }
    } catch {
        Write-Host "Error searching $path"
    }
}
Write-Host "NOT FOUND"
