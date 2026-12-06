$compilers = @(
    Get-Command clang-cl.exe -All -CommandType Application -ErrorAction SilentlyContinue |
        ForEach-Object { $_.Source }

    if ($env:llvmX64) {
        $bundledCompiler = Join-Path $env:llvmX64 'clang-cl.exe'
        if (Test-Path -LiteralPath $bundledCompiler -PathType Leaf) {
            $bundledCompiler
        }
    }
) | Select-Object -Unique

if (-not $compilers) {
    Write-Warning 'No clang-cl.exe found on PATH or in Visual Studio''s x64 LLVM directory.'
}

foreach ($compiler in $compilers) {
    Write-Output "=== $compiler ==="
    & $compiler --version
    if ($LASTEXITCODE -ne 0) {
        Write-Warning "Could not query the version of $compiler (exit code $LASTEXITCODE)."
    }
}

exit 0
