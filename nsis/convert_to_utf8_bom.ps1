#
# Copyright 2026 hesphoros
# 
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
# 
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
# 
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.
#
# Convert NSIS scripts/license to UTF-8 with BOM, and keep Chinese InstallOptions
# INI files in UTF-16 LE with BOM (required by Unicode InstallOptions::make_unicode
# so Chinese text does not decode as the OS ANSI code page).

$utf8BomFiles = @(
    "installer.nsi",
    "installer_license_Chinese.txt"
)

$utf16BomFiles = @(
    "InstallOptions_Chinese.ini",
    "InstallOptions2_Chinese.ini"
)

foreach ($file in $utf8BomFiles) {
    $filePath = Join-Path $PSScriptRoot $file
    if (Test-Path $filePath) {
        $bytes = [System.IO.File]::ReadAllBytes($filePath)
        # Only convert when the file does not already start with a UTF-8 BOM,
        # so re-running the build does not rewrite (and dirty) unchanged files.
        if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) {
            Write-Host "  Skipped (already UTF-8 BOM): $file" -ForegroundColor Gray
        } else {
            Write-Host "Converting $file to UTF-8 with BOM..."
            $content = Get-Content $filePath -Raw -Encoding UTF8
            [System.IO.File]::WriteAllText($filePath, $content, [System.Text.UTF8Encoding]::new($true))
            Write-Host "  Done: $file" -ForegroundColor Green
        }
    } else {
        Write-Host "  Warning: $file not found" -ForegroundColor Yellow
    }
}

foreach ($file in $utf16BomFiles) {
    $filePath = Join-Path $PSScriptRoot $file
    if (Test-Path $filePath) {
        $bytes = [System.IO.File]::ReadAllBytes($filePath)
        if ($bytes.Length -ge 2 -and $bytes[0] -eq 0xFF -and $bytes[1] -eq 0xFE) {
            Write-Host "  Skipped (already UTF-16 LE BOM): $file" -ForegroundColor Gray
        } else {
            Write-Host "Converting $file to UTF-16 LE with BOM..."
            $content = Get-Content $filePath -Raw -Encoding UTF8
            [System.IO.File]::WriteAllText($filePath, $content, [System.Text.UnicodeEncoding]::new($false, $true))
            Write-Host "  Done: $file" -ForegroundColor Green
        }
    } else {
        Write-Host "  Warning: $file not found" -ForegroundColor Yellow
    }
}

Write-Host "`nConversion completed!" -ForegroundColor Green
