# comparar_cuadros.ps1 - compara dos volcados por cuadro: el de MAME (tools/mame_frames.lua) y el del
# recompilador (simpsons-cli --dump-frames). Uso, desde la raiz del repo:
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\comparar_cuadros.ps1 build\mame_frames.txt build\recomp_frames.txt
# Compara por separado las escrituras y lecturas de sonido (W e I, en orden) y los hashes de RAM (H, por cuadro).
# Las lineas que empiezan por # (cabecera y resumen) no se comparan. Solo ASCII, para que PowerShell 5.1 lo lea bien.
param(
    [Parameter(Mandatory = $true)] [string] $Mame,
    [Parameter(Mandatory = $true)] [string] $Recomp
)

function Read-Dump([string] $path) {
    Get-Content -LiteralPath $path | Where-Object { $_ -notmatch '^#' -and $_.Trim() -ne '' }
}

$a = @(Read-Dump $Mame)
$b = @(Read-Dump $Recomp)
$sa = @($a | Where-Object { $_ -notmatch '^H ' })
$sb = @($b | Where-Object { $_ -notmatch '^H ' })

# Escrituras e IRQ del sonido, linea a linea (el orden importa: cada linea lleva su cuadro)
$diffs = 0
$primera = $null
$total = [Math]::Max($sa.Count, $sb.Count)
for ($i = 0; $i -lt $total; $i++) {
    $x = if ($i -lt $sa.Count) { $sa[$i] } else { '<fin>' }
    $y = if ($i -lt $sb.Count) { $sb[$i] } else { '<fin>' }
    if ($x -ne $y) {
        $diffs++
        if ($null -eq $primera) { $primera = "linea $($i + 1): MAME [$x] / recomp [$y]" }
    }
}
Write-Output ("Sonido (W/I): MAME {0} lineas, recomp {1}; lineas distintas: {2}" -f $sa.Count, $sb.Count, $diffs)
if ($primera) { Write-Output ("  primera diferencia en " + $primera) }

# Hashes de RAM por cuadro (H cuadro ram zram)
$ha = @{}
foreach ($l in ($a | Where-Object { $_ -match '^H ' })) {
    $p = $l -split ' '
    $ha[[int]$p[1]] = "$($p[2]) $($p[3])"
}
$hb = @{}
foreach ($l in ($b | Where-Object { $_ -match '^H ' })) {
    $p = $l -split ' '
    $hb[[int]$p[1]] = "$($p[2]) $($p[3])"
}
$comunes = 0
$iguales = 0
$primerH = $null
foreach ($k in ($ha.Keys | Sort-Object)) {
    if ($hb.ContainsKey($k)) {
        $comunes++
        if ($ha[$k] -eq $hb[$k]) { $iguales++ }
        elseif ($null -eq $primerH) { $primerH = $k }
    }
}
Write-Output ("RAM (H): {0} cuadros comunes, {1} con el mismo hash" -f $comunes, $iguales)
if ($null -ne $primerH) { Write-Output ("  primer cuadro con hash distinto: {0}" -f $primerH) }
