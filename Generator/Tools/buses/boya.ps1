# Avtobusların boyası (4096x4096): yan, ön və arxa üzlər metrlə çəkilir. Rənglər və naxışlar istifadəçinin verdiyi fotolara görədir. İstehsalçının nişanları qoyulmur.
param([string]$Out = "$PSScriptRoot\out")
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force $Out | Out-Null
$Metr = 4096 / 12.2
function New-Sheet { $script:B = New-Object Drawing.Bitmap 4096, 4096; $script:G = [Drawing.Graphics]::FromImage($B); $G.SmoothingMode = 'AntiAlias'; $G.TextRenderingHint = 'AntiAlias'; $G.InterpolationMode = 'HighQualityBicubic'; $G.Clear([Drawing.Color]::White) }
# View: R sağ yan (qapılar), L sol yan, F ön, A arxa. a: yan üçün uzunluq (burun +), ön və arxa üçün en (sağ +)
function P([string]$v, [double]$a, [double]$z) { switch ($v) { 'R' { $x = ($a + 6.1) * $Metr; $y = 0 } 'L' { $x = (6.1 - $a) * $Metr; $y = 1024 } 'F' { $x = (1.4 - $a) * $Metr; $y = 2048 } 'A' { $x = 1024 + ($a + 1.4) * $Metr; $y = 2048 } }; New-Object Drawing.PointF ([float]$x), ([float]($y + (3.25 - $z) * $Metr)) }
function C($h) { [Drawing.ColorTranslator]::FromHtml($h) }
function Poly([string]$v, [string]$c, [double[]]$pts) { $l = @(); for ($i = 0; $i -lt $pts.Count; $i += 2) { $l += P $v $pts[$i] $pts[$i + 1] }; $b = New-Object Drawing.SolidBrush (C $c); $G.FillPolygon($b, [Drawing.PointF[]]$l); $b.Dispose() }
function Rect([string]$v, [string]$c, [double]$a0, [double]$a1, [double]$z0, [double]$z1) { Poly $v $c @($a0, $z0, $a1, $z0, $a1, $z1, $a0, $z1) }
# hamar lent: orta xətt və hər nöqtədə en
function Wave($v, $c, $pts) { $up = @(); $dn = @(); for ($i = 0; $i -lt $pts.Count; $i += 3) { $up += P $v $pts[$i] ($pts[$i + 1] + $pts[$i + 2] / 2); $dn += P $v $pts[$i] ($pts[$i + 1] - $pts[$i + 2] / 2) }; $p = New-Object Drawing.Drawing2D.GraphicsPath; $p.AddCurve([Drawing.PointF[]]$up, 0.5); [array]::Reverse($dn); $p.AddCurve([Drawing.PointF[]]$dn, 0.5); $p.CloseFigure(); $b = New-Object Drawing.SolidBrush (C $c); $G.FillPath($b, $p); $b.Dispose() }
function Line([string]$v, [string]$c, [double]$w, [double[]]$pts) { $l = @(); for ($i = 0; $i -lt $pts.Count; $i += 2) { $l += P $v $pts[$i] $pts[$i + 1] }; $e = New-Object Drawing.Pen (C $c), ([float]($w * $Metr)); $e.LineJoin = 'Round'; $G.DrawLines($e, [Drawing.PointF[]]$l); $e.Dispose() }
function Dot([string]$v, [string]$c, [double]$a, [double]$z, [double]$r) { $q = P $v $a $z; $k = $r * $Metr; $b = New-Object Drawing.SolidBrush (C $c); $G.FillEllipse($b, [float]($q.X - $k), [float]($q.Y - $k), [float](2 * $k), [float](2 * $k)); $b.Dispose() }
function Word([string]$v, [string]$c, [string]$t, [double]$a, [double]$z, [double]$h, $font = 'Segoe UI', $style = 'Bold', $al = 'Center') { $f = New-Object Drawing.Font $font, ([float]($h * $Metr * 1.35)), ([Drawing.FontStyle]$style), 'Pixel'; $m = New-Object Drawing.StringFormat; $m.Alignment = $al; $m.LineAlignment = 'Center'; $b = New-Object Drawing.SolidBrush (C $c); $G.DrawString($t, $f, $b, (P $v $a $z), $m); $b.Dispose(); $f.Dispose() }
function Grade([string]$v, [string]$c0, [string]$c1, [double]$a0, [double]$a1, [double]$z0, [double]$z1) { $p0 = P $v $a0 $z1; $p1 = P $v $a1 $z0; $x = [Math]::Min($p0.X, $p1.X); $w = [Math]::Abs($p0.X - $p1.X); $r = New-Object Drawing.RectangleF $x, $p0.Y, $w, ($p1.Y - $p0.Y); $b = New-Object Drawing.Drawing2D.LinearGradientBrush $r, (C $c0), (C $c1), 90; $G.FillRectangle($b, $r); $b.Dispose() }
# piktoqramlar: mavi dairədə piyada, əlil arabası, uşaq arabası
function Icons($v, $list, $z, $r) { foreach ($q in $list) { Dot $v '#ffffff' $q[1] $z ($r * 1.08); Dot $v '#1f6fd0' $q[1] $z $r; $a = $q[1]; $k = if ($v -eq 'F' -or $v -eq 'L') { -1 } else { 1 }; switch ($q[0]) { 'man' { Dot $v '#ffffff' $a ($z + $r * .55) ($r * .17); Line $v '#ffffff' ($r * .26) @($a, ($z + $r * .3), $a, ($z - $r * .1)); Line $v '#ffffff' ($r * .14) @(($a - $r * .2), ($z - $r * .65), $a, ($z - $r * .1), ($a + $r * .2), ($z - $r * .65)) } 'chair' { Dot $v '#ffffff' ($a - $k * $r * .1) ($z + $r * .55) ($r * .15); Line $v '#ffffff' ($r * .15) @(($a - $k * $r * .1), ($z + $r * .35), ($a - $k * $r * .1), ($z - $r * .05), ($a + $k * $r * .35), ($z - $r * .05), ($a + $k * $r * .5), ($z - $r * .5)); $c0 = P $v ($a - $k * $r * .05) ($z - $r * .25); $e = New-Object Drawing.Pen ([Drawing.Color]::White), ([float]($r * .13 * $Metr)); $d = $r * .4 * $Metr; $G.DrawArc($e, [float]($c0.X - $d), [float]($c0.Y - $d), [float](2 * $d), [float](2 * $d), 40, 230); $e.Dispose() } 'pram' { Line $v '#ffffff' ($r * .15) @(($a - $r * .5), ($z + $r * .4), ($a - $r * .3), ($z), ($a + $r * .4), ($z), ($a + $r * .4), ($z + $r * .35)); Dot $v '#ffffff' ($a - $r * .2) ($z - $r * .35) ($r * .16); Dot $v '#ffffff' ($a + $r * .3) ($z - $r * .35) ($r * .16) } } } }

# ---------- BakuBus: qırmızı, 12 m, qazla işləyən
New-Sheet
$red = '#b01c2b'; $red2 = '#d21f2c'; $dark = '#8f1522'; $blk = '#0c0d10'; $grey = '#8d9095'; $wh = '#f2f3f4'
foreach ($v in 'R', 'L') {
    Rect $v $red -6.1 6.1 0.2 3.25; Grade $v '#b8202f' '#9d1826' -6.1 6.1 0.2 1.22
    Rect $v $blk -5.62 6.1 1.2 2.86; Rect $v '#e9eaec' -6.1 6.1 2.86 3.25
    # sürücü pəncərəsinin altında qara sahə önə doğru enir
    Poly $v $blk @(3.95, 1.21, 6.1, .98, 6.1, 1.3, 3.95, 1.3)
    Rect $v '#c9202d' 5.35 6.1 .2 .97
    # üst ağ dalğa: qabaqdan qalxıb arxaya qədər nazilir
    Wave $v $wh @(3.62, 2.34, .02, 3.4, 2.5, .07, 3.05, 2.63, .1, 2.5, 2.7, .1, 1.0, 2.725, .085, -1.5, 2.72, .065, -4.2, 2.69, .035, -5.6, 2.66, .008)
    # ön təkərin yanında ağ dalğa
    Wave $v $wh @(4.95, .60, .01, 4.6, .62, .06, 4.2, .73, .095, 3.8, .95, .11, 3.4, 1.10, .1, 3.0, 1.10, .07, 2.55, .97, .012)
    foreach ($a in 4.05, 2.2, 1.0, -.55, -1.9, -3.75, -4.9) { Line $v $dark .008 @($a, .28, $a, 1.2) }
    Line $v '#5d0d16' .012 @(-6.1, .33, 6.1, .33)
}
Word 'L' $wh 'BAKI BUS' 5.28 .86 .1; Word 'L' $wh '15502' 4.62 .86 .115
Word 'R' $wh 'BAKI BUS' -1.28 1.02 .092; Word 'R' $wh '15502' -1.28 .84 .105; Word 'R' $wh '141' 1.75 .98 .1; Word 'R' '#e8d6d8' 'Çağrı mərkəzi' 1.75 .87 .04
Word 'L' $wh '15502' -5.45 1.02 .06; Word 'L' $wh '141' -4.5 .98 .1; Word 'L' '#e8d6d8' 'Çağrı mərkəzi' -4.5 .87 .04
# reklam lövhəsi
Rect 'L' '#15161a' -1.62 .92 .50 1.17; Grade 'L' '#bfe3ef' '#e8f6fa' -1.56 .86 .555 1.115; Poly 'L' '#2aa6c4' @(.86, .555, .86, 1.115, .62, .555); Poly 'L' '#39a657' @(.86, .555, .86, .80, .74, .555); Word 'L' '#d3202e' 'BAKI' .1 .92 .13; Word 'L' '#1f7f9a' 'sizin şəhəriniz!' -.62 .73 .095
Word 'L' '#c9ccd2' 'CNG' 2.72 1.15 .055 'Segoe UI' 'Bold'
Rect 'L' '#17181b' -5.55 -4.95 1.3 2.45; for ($z = 1.36; $z -lt 2.4; $z += .07) { Line 'L' '#33353a' .016 @(-5.5, $z, -5.0, $z) }
# ön üz
$v = 'F'; Rect $v $blk -1.4 1.4 .2 3.25; Rect $v '#e9eaec' -1.4 1.4 2.9 3.25
Poly $v $red2 @(-1.4, .2, 1.4, .2, 1.4, .97, 1.12, .93, 1.06, .55, .72, .46, -.72, .46, -1.06, .55, -1.12, .93, -1.4, .97)
# boz qanad: yanlardan ortaya enir
Poly $v $grey @(-1.27, 1.02, -.70, .93, .70, .93, 1.27, 1.02, 1.27, .90, .74, .745, -.74, .745, -1.27, .90); Poly $v '#a9acb1' @(-1.27, 1.02, -.70, .93, .70, .93, 1.27, 1.02, 1.27, .985, .70, .895, -.70, .895, -1.27, .985)
Poly $v '#101114' @(-.74, .73, .74, .73, .70, .48, -.70, .48)
foreach ($s in -1, 1) { Poly $v '#0a0b0d' @(($s * .76), .735, ($s * 1.13), .86, ($s * 1.10), .57, ($s * .74), .49); for ($i = 0; $i -lt 6; $i++) { $z = .55 + $i * .045; Line $v '#4b4e55' .014 @(($s * .79), $z, ($s * (.90 + $i * .008)), ($z + .03)) }; Poly $v '#0a0b0d' @(($s * .80), .40, ($s * 1.17), .46, ($s * 1.20), .33, ($s * .92), .29) }
Icons $v @(@('chair', .80), @('man', .60), @('pram', .40)) 1.11 .085; Word $v $wh 'BAKI BUS' -.05 1.125 .095; Word $v $wh '15502' -.42 .60 .115; Word $v $wh 'Bakı Bus' .28 .60 .1 'Segoe Script' 'Bold'
Poly $v '#1d8a4a' @(.72, .37, .66, .43, .60, .37, .66, .31); Word $v '#ffffff' 'CNG' .66 .37 .028
Rect $v '#f4f4f4' -.26 .26 .26 .37; Line $v '#15161a' .006 @(-.26, .26, .26, .26, .26, .37, -.26, .37, -.26, .26); Word $v '#15161a' '99-BB-502' 0 .315 .062 'Bahnschrift' 'Bold'
# arxa üz
$v = 'A'; Rect $v $red -1.4 1.4 .2 3.25; Rect $v '#e9eaec' -1.4 1.4 2.86 3.25; Rect $v $blk -1.12 1.12 1.42 2.86; Rect $v '#121316' -.92 .92 .62 1.18; for ($z = .68; $z -lt 1.15; $z += .06) { Line $v '#34363b' .018 @(-.88, $z, .88, $z) }
Rect $v '#0d0e11' -1.4 1.4 .2 .40; Rect $v '#f4f4f4' -.26 .26 .44 .55; Word $v '#15161a' '99-BB-502' 0 .495 .062 'Bahnschrift' 'Bold'; Word $v $wh 'BAKI BUS' -.55 1.30 .1; Word $v $wh '15502' .62 1.30 .1
# dam qutusunun yan yazısı: 2048..4096 x 2600..2900 (5,2 m x 0,76 m)
$G.FillRectangle([Drawing.Brushes]::White, 2048, 2048, 2048, 2048); $f = New-Object Drawing.Font 'Georgia', 62, ([Drawing.FontStyle]::Italic), 'Pixel'; $br = New-Object Drawing.SolidBrush (C '#5d6b62'); $G.DrawString("Təmiz Bakı və sağlam gələcək üçün`nictimai nəqliyyatdan istifadə edək!", $f, $br, 2380, 2650)
$lf = New-Object Drawing.Drawing2D.GraphicsPath; $lf.AddBezier(2180, 2850, 2190, 2680, 2320, 2700, 2350, 2790); $lf.AddBezier(2350, 2790, 2330, 2860, 2260, 2880, 2180, 2850); $G.FillPath((New-Object Drawing.SolidBrush (C '#3fa648')), $lf); $pn = New-Object Drawing.Pen (C '#2d7f37'), 10; $G.DrawBezier($pn, 2180, 2850, 2300, 2890, 2450, 2880, 2560, 2850)
$cv = New-Object Drawing.Drawing2D.GraphicsPath; $cv.AddBezier(3700, 2900, 3760, 2700, 3900, 2620, 4096, 2600); $cv.AddLine(4096, 2600, 4096, 2900); $cv.CloseFigure(); $G.FillPath((New-Object Drawing.SolidBrush (C '#45a94e')), $cv); $cv2 = New-Object Drawing.Drawing2D.GraphicsPath; $cv2.AddBezier(3860, 2900, 3920, 2780, 4000, 2720, 4096, 2700); $cv2.AddLine(4096, 2700, 4096, 2900); $cv2.CloseFigure(); $G.FillPath((New-Object Drawing.SolidBrush (C '#1f7a35')), $cv2)
$B.Save("$Out\bakubus.png"); $G.Dispose(); $B.Dispose()

# ---------- Xaliq Faiqoğlu: bənövşəyi, damalı zolaq, ağ dam. Digər şirkətlər (sade): eyni kuzov, ağ, yazısız
foreach ($kind in 'faiqoglu', 'sade') {
$own = $kind -eq 'faiqoglu'
New-Sheet
if ($own) { $mg = '#c23fc0'; $mgd = '#93298f' } else { $mg = '#dfe1e4'; $mgd = '#a9acb2' }; $white = '#f4f4f6'
function Checker($v, $path) { # zolaq 3 cərgədir, yolu izləyir
    $h = .062; $w = .062; for ($i = 0; $i -lt $path.Count - 2; $i += 2) { $a0 = $path[$i]; $z0 = $path[$i + 1]; $a1 = $path[$i + 2]; $z1 = $path[$i + 3]; $n = [Math]::Max(1, [Math]::Round([Math]::Abs($a1 - $a0) / $w)); for ($k = 0; $k -lt $n; $k++) { $p = $a0 + ($a1 - $a0) * $k / $n; $q = $a0 + ($a1 - $a0) * ($k + 1) / $n; $zp = $z0 + ($z1 - $z0) * $k / $n; $zq = $z0 + ($z1 - $z0) * ($k + 1) / $n; $id = [int][Math]::Round($p / $w); for ($r = 0; $r -lt 3; $r++) { $c = if ((($id + $r) % 2) -eq 0) { '#f6f4f7' } else { $mg }; Poly $v $c @($p, ($zp + $r * $h), $q, ($zq + $r * $h), $q, ($zq + ($r + 1) * $h), $p, ($zp + ($r + 1) * $h)) } } } }
foreach ($v in 'R', 'L') {
    Rect $v $blk -6.1 6.1 .2 3.25; Rect $v $white -6.1 6.1 2.9 3.25
    $path = if ($v -eq 'R') { @(-5.9, 1.14, -1.6, 1.10, -.7, .96, 2.3, .86, 3.0, .90, 3.7, 1.14, 4.15, 1.2) } else { @(-5.9, 1.14, -1.6, 1.10, -.6, .96, 2.2, .86, 3.0, .92, 3.9, 1.16, 5.75, 1.2) }
    $skirt = @(-6.1, .2) ; $skirt += @(-6.1, 1.14); for ($i = 0; $i -lt $path.Count; $i += 2) { $skirt += $path[$i]; $skirt += ($path[$i + 1] + .01) }; $skirt += @(6.1, 1.2, 6.1, .2); Poly $v $mg $skirt
    if ($own) { Checker $v $path }
    foreach ($a in 2.2, 1.5, -.7, -2.0, -3.9, -5.0) { Line $v $mgd .008 @($a, .28, $a, .86) }; Line $v '#4b1449' .012 @(-6.1, .32, 6.1, .32)
}
if ($own) { Word 'R' $white 'BAKI  18121' 2.35 1.33 .062; Word 'L' $white 'XALİQ FAİQOĞLU' .8 .60 .11 'Segoe UI' 'Bold'; Word 'L' $white '18121' -4.4 .80 .09; Word 'R' $white 'XALİQ FAİQOĞLU' -3.05 .62 .075 }
$v = 'F'; Rect $v $mg -1.4 1.4 .2 3.25; Rect $v $white -1.4 1.4 2.93 3.25
# şüşənin altındakı qara sahə ortaya enir
$l = @(-1.4, 2.93, 1.4, 2.93, 1.4, 1.17); for ($a = 1.3; $a -ge -1.31; $a -= .1) { $l += $a; $l += (.95 + .2 * [Math]::Pow([Math]::Abs($a) / 1.3, 1.6)) }; $l += @(-1.4, 1.17); Poly $v $blk $l
foreach ($s in -1, 1) { Poly $v '#0a0b0d' @(($s * 1.30), .90, ($s * 1.02), .80, ($s * .50), .66, ($s * .46), .59, ($s * .84), .585, ($s * 1.18), .64, ($s * 1.30), .73); Poly $v '#0a0b0d' @(($s * 1.24), .50, ($s * 1.02), .35, ($s * 1.16), .33, ($s * 1.26), .38) }
Line $v $mgd .01 @(-1.0, .44, -.6, .40, .6, .40, 1.0, .44); Icons $v @(@('man', .78), @('chair', .60)) .905 .075
if ($own) { Dot $v $white 0 .83 .075; Dot $v $mg 0 .83 .062; Line $v $white .016 @(-.035, .80, 0, .855, .035, .80); Word $v $white 'XALİQ FAİQOĞLU' 0 .705 .058 }
Rect $v '#f4f4f4' -.26 .26 .455 .57; Line $v '#15161a' .006 @(-.26, .455, .26, .455, .26, .57, -.26, .57, -.26, .455); Word $v '#15161a' '99-XF-737' 0 .513 .065 'Bahnschrift' 'Bold'
$v = 'A'; Rect $v $mg -1.4 1.4 .2 3.25; Rect $v $white -1.4 1.4 2.9 3.25; Rect $v $blk -1.15 1.15 1.36 2.9; Rect $v '#121316' -.9 .9 .60 1.08; for ($z = .66; $z -lt 1.05; $z += .06) { Line $v '#34363b' .018 @(-.86, $z, .86, $z) }; if ($own) { Checker $v @(-1.28, 1.14, 1.28, 1.14) }; Rect $v '#f4f4f4' -.26 .26 .42 .53; Word $v '#15161a' '99-XF-737' 0 .475 .062 'Bahnschrift' 'Bold'
$G.FillRectangle([Drawing.Brushes]::White, 2048, 2048, 2048, 2048)
$B.Save("$Out\$kind.png"); $G.Dispose(); $B.Dispose()
}
# yalnız nümayiş şəkilləri üçün lövhə yazıları (oyunda yazını avtobusun marşrutu verir)
foreach ($q in @('bakubus', '88   Azadlıq prospekti m/st'), @('faiqoglu', '18   Nizami bağı')) { $B = New-Object Drawing.Bitmap 1024, 160; $G = [Drawing.Graphics]::FromImage($B); $G.TextRenderingHint = 'AntiAlias'; $G.Clear((C '#050505')); $f = New-Object Drawing.Font 'Segoe UI', 72, ([Drawing.FontStyle]::Bold), 'Pixel'; $m = New-Object Drawing.StringFormat; $m.Alignment = 'Center'; $m.LineAlignment = 'Center'; $G.DrawString($q[1], $f, (New-Object Drawing.SolidBrush (C '#ff9a1f')), (New-Object Drawing.RectangleF 0, 0, 1024, 160), $m); $B.Save("$Out\led_$($q[0]).png"); $G.Dispose(); $B.Dispose() }
Get-ChildItem $Out | Select-Object Name, Length
