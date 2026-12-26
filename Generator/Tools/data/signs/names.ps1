Add-Type -AssemblyName System.Drawing
$d=Split-Path $MyInvocation.MyCommand.Path; $out=Join-Path $d '..\..\..\Assets\Baku\Resources\Textures'; $where=Join-Path $d '..'; if($env:BAKU_REGION){ $where=Join-Path $d "..\full\regions\$($env:BAKU_REGION)"; $out=Join-Path $where 'out\Textures' }
$list=[IO.File]::ReadAllText((Join-Path $where 'names.json'),[Text.Encoding]::UTF8) | ConvertFrom-Json
$sf=New-Object Drawing.StringFormat; $sf.Alignment='Center'; $sf.LineAlignment='Center'; $sf.FormatFlags='NoWrap'
$fonts='Segoe UI','Arial','Georgia','Trebuchet MS','Verdana'; $cache=@{}
foreach($a in 0..3){ $b=New-Object Drawing.Bitmap 4096,4096,([Drawing.Imaging.PixelFormat]::Format24bppRgb); $g=[Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAliasGridFit'; $i=0
 foreach($s in $list){ $i++; if($s.at -ne $a){continue}; $bg=New-Object Drawing.SolidBrush ([Drawing.ColorTranslator]::FromHtml($s.bg)); $fg=New-Object Drawing.SolidBrush ([Drawing.ColorTranslator]::FromHtml($s.fg)); $g.FillRectangle($bg,$s.x,$s.y,$s.w,64); $g.DrawRectangle((New-Object Drawing.Pen $fg.Color,2),$s.x+3,$s.y+3,$s.w-7,57)
  $fam=if($s.cls -eq 'civic'){'Georgia'}else{$fonts[$i % 5]}; $size=40; do{ $k="$fam$size"; if(-not $cache[$k]){$cache[$k]=New-Object Drawing.Font $fam,$size,([Drawing.FontStyle]::Bold),([Drawing.GraphicsUnit]::Pixel)}; $m=$g.MeasureString($s.text,$cache[$k]).Width; $size-=3 } while($m -gt $s.w-14 -and $size -gt 12)
  $g.DrawString($s.text,$cache[$k],$fg,(New-Object Drawing.RectangleF $s.x,($s.y+1),$s.w,64),$sf) }
 $g.Dispose(); $b.Save("$out\names$a.png",[Drawing.Imaging.ImageFormat]::Png); $b.Dispose() }
