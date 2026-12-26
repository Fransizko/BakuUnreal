# Draws the shop boards (one atlas per call: -atlas N), the advertising posters and the outlines of the raised letters (-atlas -1)
param([int]$atlas=0)
Add-Type -AssemblyName System.Drawing
$d=Split-Path $MyInvocation.MyCommand.Path; $out=Join-Path $d '..\..\..\Assets\Baku\Resources\Textures'; $where=Join-Path $d '..'; if($env:BAKU_REGION){ $where=Join-Path $d "..\full\regions\$($env:BAKU_REGION)"; $out=Join-Path $where 'out\Textures' }; $data=Join-Path $d '..'
$sf=New-Object Drawing.StringFormat; $sf.Alignment='Center'; $sf.LineAlignment='Center'; $sf.FormatFlags='NoWrap'
function C($h){ [Drawing.ColorTranslator]::FromHtml($h) }
function Fit($g,$t,$fam,$style,$max,$w){ $s=$max; do{ $f=New-Object Drawing.Font $fam,$s,$style,([Drawing.GraphicsUnit]::Pixel); $m=$g.MeasureString($t,$f).Width; if($m -le $w -or $s -lt 16){ return $f }; $f.Dispose(); $s=[int]($s*[math]::Min(.96,$w/$m)) } while($true) }
if($atlas -ge 0){
 $b=New-Object Drawing.Bitmap 8192,8192,([Drawing.Imaging.PixelFormat]::Format24bppRgb); $g=[Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAlias'
 $J=[IO.File]::ReadAllText("$where\boards.json",[Text.Encoding]::UTF8) | ConvertFrom-Json; $fonts='Segoe UI Semibold','Trebuchet MS','Georgia','Arial','Verdana','Palatino Linotype','Century Gothic','Tahoma'; $i=0
 foreach($s in $J.cells){ $i++; if($s.at -ne $atlas){continue}; $x=$s.x; $y=$s.y; $bg=C $s.bg; $br=New-Object Drawing.SolidBrush $bg; $g.FillRectangle($br,$x,$y,1024,128); if($s.plain){ $br.Dispose(); continue }
  $fg=C $s.fg; $fb=New-Object Drawing.SolidBrush $fg; $r=New-Object Drawing.RectangleF ($x+16),($y+4),992,122; $h=[math]::Abs($s.t.GetHashCode()); $line=New-Object Drawing.Pen ([Drawing.Color]::FromArgb(150,$fg)),3
  if($s.kind -match 'pharmacy'){ $g.FillRectangle($fb,$x+34,$y+50,64,26); $g.FillRectangle($fb,$x+53,$y+31,26,64); $r=New-Object Drawing.RectangleF ($x+112),($y+4),890,122; $f=Fit $g $s.t 'Arial Black' 'Regular' 84 870 }
  elseif($s.cls -eq 'civic'){ $g.DrawRectangle($line,$x+8,$y+8,1007,111); $f=Fit $g $s.t 'Georgia' 'Bold' 66 950 }
  elseif($s.cls -eq 'hotel'){ $f=Fit $g $s.t 'Palatino Linotype' 'Bold' 84 940 }
  else { switch($h % 5){ 1 { $g.DrawRectangle($line,$x+10,$y+10,1003,107) } 2 { $g.FillRectangle($fb,$x,$y+116,1024,5) } 3 { $g.FillEllipse($fb,$x+26,$y+52,22,22); $g.FillEllipse($fb,$x+976,$y+52,22,22) } }
   $st=if(($h -shr 4) % 3 -eq 0){'Italic'}else{'Bold'}; $f=Fit $g $s.t $fonts[($h -shr 7) % 8] $st 88 920 }
  $sh=New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(70,0,0,0)); $r2=$r; $r2.Offset(3,4); $g.DrawString($s.t,$f,$sh,$r2,$sf); $g.DrawString($s.t,$f,$fb,$r,$sf); $f.Dispose(); $br.Dispose(); $fb.Dispose(); $sh.Dispose() }
 $g.Dispose(); $b.Save("$out\signs$atlas.png",[Drawing.Imaging.ImageFormat]::Png); $b.Dispose(); "boards$atlas done"
} else {
 # outlines of raised letters: polygons in units of the letter height (100 = one em)
 $J=[IO.File]::ReadAllText("$data\letters_in.json",[Text.Encoding]::UTF8) | ConvertFrom-Json; $o=@{}
 $path={ param($t,$fam,$em,$x0) $p=New-Object Drawing.Drawing2D.GraphicsPath; $ff=New-Object Drawing.FontFamily $fam; $st=if($ff.IsStyleAvailable([Drawing.FontStyle]::Bold)){1}else{0}; $fmt=[Drawing.StringFormat]::GenericTypographic.Clone(); $fmt.FormatFlags='MeasureTrailingSpaces'; $p.AddString($t,$ff,$st,$em,(New-Object Drawing.PointF $x0,0),$fmt); $p.Flatten((New-Object Drawing.Drawing2D.Matrix),.7); $gg=[Drawing.Graphics]::FromHwnd([IntPtr]::Zero); $gg.PageUnit='Pixel'; $w=$gg.MeasureString($t,(New-Object Drawing.Font $ff,$em,$st,([Drawing.GraphicsUnit]::Pixel)),100000,$fmt).Width; $gg.Dispose()
  $polys=@(); if($p.PointCount){ $cur=@(); for($k=0;$k -lt $p.PointCount;$k++){ if(($p.PathTypes[$k] -band 7) -eq 0 -and $cur.Count){ $polys+=,$cur; $cur=@() }; $q=$p.PathPoints[$k]; $cur+=,@([math]::Round($q.X,2),[math]::Round($q.Y,2)) }; if($cur.Count){ $polys+=,$cur } }; @{ polys=$polys; w=$w } }
 foreach($s in $J){ $x=0; $parts=@(); foreach($q in $s.parts){ $r=& $path $q[0] $q[2] 100 $x; $parts+=@{ color=$q[1]; polys=$r.polys }; $x+=$r.w }; $sub=$null; if($s.sub){ $r=& $path $s.sub[0] 'Trebuchet MS' 100 0; $sub=@{ color=$s.sub[1]; polys=$r.polys; w=$r.w } }; $o[$s.id]=@{ parts=$parts; w=$x; sub=$sub } }
 [IO.File]::WriteAllText("$data\letters.json",(ConvertTo-Json $o -Depth 9 -Compress),(New-Object Text.UTF8Encoding $false)); "letters $($o.Count)"
 # posters: 4 x 4 cells of 256 x 384
 $b=New-Object Drawing.Bitmap 1024,1536,([Drawing.Imaging.PixelFormat]::Format24bppRgb); $g=[Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAlias'; $rnd=New-Object Random 7
 $T=@(@('#d81e2c','#ffd400',"END$([char]0x130)R$([char]0x130)M",'-30%'),@('#ffd400','#d81e2c',"SUPER Q$([char]0x130)YM$([char]0x18F)T",'1.99'),@('#2f9a2b','#ffffff',"T$([char]0x18F)Z$([char]0x18F) MEYV$([char]0x18F)",'2.49'),@('#f07c1b','#ffffff',"H$([char]0x18F)R G$([char]0xDC)N",'-20%'),@('#ffffff','#d81e2c','1 + 1',"H$([char]0x18F)D$([char]0x130)YY$([char]0x18F)"),@('#14539a','#ffffff',"YEN$([char]0x130)",'2027'),@('#ffffff','#0f8a43',"SA$([char]0x11E)LAMLIQ",'24 / 7'),@('#6d1f7a','#ffffff',"G$([char]0xD6)Z$([char]0x18F)LL$([char]0x130)K",'-15%'))
 for($i=0;$i -lt 16;$i++){ $q=$T[$i % 8]; $x=($i%4)*256; $y=[math]::Floor($i/4)*384; $bb=New-Object Drawing.SolidBrush (C $q[0]); $ff=New-Object Drawing.SolidBrush (C $q[1]); $g.FillRectangle($bb,$x,$y,256,384); $w=New-Object Drawing.SolidBrush ([Drawing.Color]::White); $g.FillEllipse($w,$x+38,$y+126,180,150)
  for($k=0;$k -lt 26;$k++){ $a=$rnd.NextDouble()*6.283; $r=$rnd.NextDouble()*52; $z=22+$rnd.Next(20); $col=@('#e23b2e','#f59a23','#ffd23c','#63b32e','#8e2a5b','#c9a36a')[$rnd.Next(6)]; if($i%8 -in 5,6,7){ $col=@('#3b6fb5','#b9c7d6','#0f8a43','#e8e8ee','#c74b86')[$rnd.Next(5)] }; $e=New-Object Drawing.SolidBrush (C $col); $g.FillEllipse($e,[float]($x+128+[math]::Cos($a)*$r-$z/2),[float]($y+202+[math]::Sin($a)*$r*.75-$z/2),$z,$z); $e.Dispose() }
  $f=Fit $g $q[2] 'Arial Black' 'Regular' 44 236; $g.DrawString($q[2],$f,$ff,(New-Object Drawing.RectangleF $x,($y+20),256,90),$sf); $f=Fit $g $q[3] 'Arial Black' 'Regular' 76 236; $g.DrawString($q[3],$f,$ff,(New-Object Drawing.RectangleF $x,($y+282),256,94),$sf) }
 $g.Dispose(); $b.Save("$out\posters.png",[Drawing.Imaging.ImageFormat]::Png); $b.Dispose(); 'posters done'
}
