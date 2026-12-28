# Smooth pictures for the screen: dial, map ring, panel, soft line, dots, arrow, pin. ui_art.ps1 -> Export/UI/*.png (white or coloured on nothing, drawn four times larger and reduced)
Add-Type -AssemblyName System.Drawing; $out=(Resolve-Path "$PSScriptRoot\..\..\Export").Path+'\UI'; New-Item -ItemType Directory -Force $out | Out-Null
function Pic($name,$w,$h,$f){ $k=3; $b=New-Object Drawing.Bitmap ($w*$k),($h*$k),([Drawing.Imaging.PixelFormat]::Format32bppArgb); $g=[Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAliasGridFit'; $g.ScaleTransform($k,$k); $g.Clear([Drawing.Color]::Transparent); & $f $g $w $h; $o=New-Object Drawing.Bitmap $w,$h,([Drawing.Imaging.PixelFormat]::Format32bppArgb); $q=[Drawing.Graphics]::FromImage($o); $q.InterpolationMode='HighQualityBicubic'; $q.PixelOffsetMode='HighQuality'; $q.CompositingMode='SourceCopy'; $q.DrawImage($b,(New-Object Drawing.Rectangle 0,0,$w,$h)); $o.Save("$out\$name.png",[Drawing.Imaging.ImageFormat]::Png); $b.Dispose(); $o.Dispose() }
function C($a,$r,$g,$b){ [Drawing.Color]::FromArgb($a,$r,$g,$b) }
function Br($c){ New-Object Drawing.SolidBrush $c }
function Pen($c,$w){ $p=New-Object Drawing.Pen $c,$w; $p.StartCap='Round'; $p.EndCap='Round'; $p }
# speedometer face, 640 px: 0 to 240, gap at the bottom
Pic 'ui_dial' 640 640 { param($g,$w,$h) $m=320; for($i=0;$i -lt 26;$i++){ $r=318-$i; $g.DrawEllipse((New-Object Drawing.Pen (C ([int](4+$i*1.1)) 0 0 0),1.6),$m-$r,$m-$r,2*$r,2*$r) }
 $path=New-Object Drawing.Drawing2D.GraphicsPath; $path.AddEllipse(28,28,584,584); $pg=New-Object Drawing.Drawing2D.PathGradientBrush $path; $pg.CenterColor=(C 205 22 28 38); $pg.SurroundColors=@((C 222 8 11 17)); $g.FillPath($pg,$path); $g.DrawEllipse((New-Object Drawing.Pen (C 70 190 210 235),2),29,29,582,582)
 $g.DrawArc((Pen (C 46 255 255 255) 15),$m-262,$m-262,524,524,135,270); $g.DrawArc((Pen (C 150 226 60 50) 15),$m-262,$m-262,524,524,(135+270*200/240),(270*40/240))
 $ft=New-Object Drawing.Font 'Segoe UI Semibold',21; $sf=New-Object Drawing.StringFormat; $sf.Alignment='Center'; $sf.LineAlignment='Center'
 for($v=0;$v -le 240;$v+=10){ $a=(135+270*$v/240)*[math]::PI/180; $big=$v%20 -eq 0; $r0=243; $r1= if($big){224}else{233}; $cl= if($v -ge 200){C 235 255 120 105}elseif($big){C 235 235 240 248}else{C 130 200 210 225}; $g.DrawLine((Pen $cl $(if($big){3.4}else{2})),[float]($m+[math]::Cos($a)*$r0),[float]($m+[math]::Sin($a)*$r0),[float]($m+[math]::Cos($a)*$r1),[float]($m+[math]::Sin($a)*$r1)); if($v%40 -eq 0){ $g.DrawString("$v",$ft,(Br $cl),[float]($m+[math]::Cos($a)*196),[float]($m+[math]::Sin($a)*196+1),$sf) } } }
# ring round the small map: shadow outside, thin light edge, four ticks
Pic 'ui_ring' 640 640 { param($g,$w,$h) $m=320; for($i=0;$i -lt 22;$i++){ $r=318-$i; $g.DrawEllipse((New-Object Drawing.Pen (C ([int](5+$i*3)) 0 0 0),1.7),$m-$r,$m-$r,2*$r,2*$r) }; $g.DrawEllipse((New-Object Drawing.Pen (C 245 14 19 27),15),$m-291,$m-291,582,582); $g.DrawEllipse((New-Object Drawing.Pen (C 120 190 210 235),2),$m-299,$m-299,598,598); $g.DrawEllipse((New-Object Drawing.Pen (C 60 190 210 235),1.6),$m-283,$m-283,566,566) }
# corners of panels, 96 px, radius 26: drawn in nine parts
Pic 'ui_panel' 96 96 { param($g,$w,$h) $r=52; $p=New-Object Drawing.Drawing2D.GraphicsPath; $p.AddArc(1,1,$r,$r,180,90); $p.AddArc(95-$r,1,$r,$r,270,90); $p.AddArc(95-$r,95-$r,$r,$r,0,90); $p.AddArc(1,95-$r,$r,$r,90,90); $p.CloseFigure(); $g.FillPath((Br (C 255 255 255 255)),$p) }
Pic 'ui_dot' 128 128 { param($g,$w,$h) $g.FillEllipse((Br (C 255 255 255 255)),3,3,122,122) }
Pic 'ui_ringdot' 128 128 { param($g,$w,$h) $g.DrawEllipse((New-Object Drawing.Pen (C 255 255 255 255),15),12,12,104,104) }
# the player: white arrow with a dark edge
Pic 'ui_me' 128 128 { param($g,$w,$h) $q=[Drawing.PointF[]]@((New-Object Drawing.PointF 64,8),(New-Object Drawing.PointF 108,116),(New-Object Drawing.PointF 64,92),(New-Object Drawing.PointF 20,116)); $e=New-Object Drawing.Pen (C 255 10 14 22),12; $e.LineJoin='Round'; $g.DrawPolygon($e,$q); $g.FillPolygon((Br (C 255 255 255 255)),$q); $g.FillPolygon((Br (C 255 208 220 236)),[Drawing.PointF[]]@((New-Object Drawing.PointF 64,8),(New-Object Drawing.PointF 108,116),(New-Object Drawing.PointF 64,92))) }
# where the road leads: a pin, its point is the middle of the lower edge
Pic 'ui_pin' 128 160 { param($g,$w,$h) $p=New-Object Drawing.Drawing2D.GraphicsPath; $p.AddArc(14,8,100,100,155,230); $p.AddLine(110,82,64,154); $p.CloseFigure(); $g.FillPath((Br (C 255 255 255 255)),$p); $g.FillEllipse((Br (C 255 12 16 24)),44,38,40,40) }
# speed limit
Pic 'ui_limit' 160 160 { param($g,$w,$h) $g.FillEllipse((Br (C 255 250 250 250)),6,6,148,148); $g.DrawEllipse((New-Object Drawing.Pen (C 255 214 28 36),17),14,14,132,132) }
Pic 'ui_glow' 64 64 { param($g,$w,$h) for($i=32;$i -gt 0;$i--){ $a=[int](255*[math]::Pow(1-$i/32,2)); $g.FillEllipse((Br (C ([math]::Min(255,[math]::Max(2,[int]($a/9)))) 255 255 255)),32-$i,32-$i,2*$i,2*$i) } }
# soft edges across the line: full in the middle, nothing at the rim
$b=New-Object Drawing.Bitmap 4,32,([Drawing.Imaging.PixelFormat]::Format32bppArgb); for($y=0;$y -lt 32;$y++){ $d=[math]::Abs(($y+.5)-16)/16; $a=[int](255*[math]::Min(1,[math]::Max(0,(1-$d)/.24))); for($x=0;$x -lt 4;$x++){ $b.SetPixel($x,$y,(C $a 255 255 255)) } }; $b.Save("$out\ui_line.png",[Drawing.Imaging.ImageFormat]::Png)
# white shapes keep white under their soft edges, otherwise a dark rim shows
foreach($n in 'ui_panel','ui_dot','ui_ringdot','ui_glow'){ $i=New-Object Drawing.Bitmap "$out\$n.png"; $o=New-Object Drawing.Bitmap $i.Width,$i.Height,([Drawing.Imaging.PixelFormat]::Format32bppArgb); for($y=0;$y -lt $i.Height;$y++){ for($x=0;$x -lt $i.Width;$x++){ $o.SetPixel($x,$y,(C $i.GetPixel($x,$y).A 255 255 255)) } }; $i.Dispose(); $o.Save("$out\$n.png",[Drawing.Imaging.ImageFormat]::Png); $o.Dispose() }
(Get-ChildItem $out).Count
