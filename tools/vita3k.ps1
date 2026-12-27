# Juega en el Vita3K propio del proyecto, guarda una captura cada vez que el guion pide foto y cierra solo ese proceso.
param([string]$Guion = '', [int]$Segundos = 100, [string]$Id = '', [switch]$Sigue)
$r = Split-Path $PSScriptRoot; $b = "$r\build\vita"; $g = "guardado"; if ($Guion) { $b = "$b\pruebas"; $g = "guardado_pruebas" }; if (-not $Id) { $Id = if ($Guion) { 'ALIN00002' } else { 'ALIN00001' } }; $fs = "$r\work\vita3k\fs\ux0"; $app = "$fs\app\$Id"; $dat = "$fs\data\alina"
New-Item -ItemType Directory -Force "$app\sce_sys", $dat, "$r\work\fotos" | Out-Null
Copy-Item "$b\eboot.bin" "$app\eboot.bin" -Force; Copy-Item "$b\param.sfo" "$app\sce_sys\param.sfo" -Force
robocopy "$r\work\datos" $dat /E /XO /NJH /NJS /NFL /NDL /NP | Out-Null
foreach ($f in 'registro.txt', 'guion.txt', 'pruebas.txt') { if (Test-Path "$dat\$f") { Remove-Item "$dat\$f" } }
if (-not $Sigue -and (Test-Path "$dat\$g")) { Remove-Item "$dat\$g" -Recurse }
if ($Guion -eq 'pruebas') { New-Item -ItemType Directory -Force "$dat\ref" | Out-Null; Copy-Item "$r\work\ref\*" "$dat\ref" -Force; 'si' | Set-Content "$dat\pruebas.txt" } elseif ($Guion) { Copy-Item "$r\$Guion" "$dat\guion.txt" }
$p = Start-Process "$r\work\vita3k\emu\Vita3K.exe" -ArgumentList '--frontend', 'sdl', '-r', $Id -WorkingDirectory "$r\work\vita3k\emu" -PassThru
$null = $p.Handle # sin esto no se puede leer el codigo de salida
Add-Type -AssemblyName System.Drawing
Add-Type -Name W -Namespace V -MemberDefinition '[DllImport("user32.dll")] public static extern bool GetClientRect(System.IntPtr h, int[] r); [DllImport("user32.dll")] public static extern bool PrintWindow(System.IntPtr h, System.IntPtr d, uint f);'
function Foto($n) { $p.Refresh(); $q = New-Object int[] 4; if ([V.W]::GetClientRect($p.MainWindowHandle, $q) -and $q[2] -gt 0) { $b = New-Object System.Drawing.Bitmap $q[2], $q[3]; $g = [System.Drawing.Graphics]::FromImage($b); $h = $g.GetHdc(); [void][V.W]::PrintWindow($p.MainWindowHandle, $h, 3); $g.ReleaseHdc($h); $b.Save("$r\work\fotos\$n.png"); $b.Dispose() } }
$t = Get-Date; $v = 0; $fin = $false
while (((Get-Date) - $t).TotalSeconds -lt $Segundos -and -not $p.HasExited -and -not $fin) { Start-Sleep -Milliseconds 150; if (Test-Path "$dat\registro.txt") { $l = @(Get-Content "$dat\registro.txt" -ErrorAction SilentlyContinue); for (; $v -lt $l.Count; $v++) { if ($l[$v] -match '^\[foto\] .*?([a-z0-9_]+)(\.bmp)?$') { Foto ('v_' + $Matches[1]) } elseif ($l[$v] -match '^\[fin\]|^pruebas ') { $fin = $true } } } }
"tiempo {0:n0} s, cerrado solo: {1}, codigo {2:x}" -f ((Get-Date) - $t).TotalSeconds, $p.HasExited, $(if ($p.HasExited) { $p.ExitCode })
if (-not $p.HasExited) { Foto 'v_ultima'; Stop-Process -Id $p.Id }
Get-Content "$dat\registro.txt" -ErrorAction SilentlyContinue | Group-Object | ForEach-Object { $_.Name } | Select-Object -First 400
