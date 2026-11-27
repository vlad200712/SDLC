# Strict B&W UML 2.5 diagram generator for Lab 5 (AutoService)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$outDir = Join-Path $PSScriptRoot "..\images"
if (!(Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir -Force | Out-Null }

function New-UmlCanvas([int]$w, [int]$h) {
    $bmp = New-Object System.Drawing.Bitmap($w, $h)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $g.Clear([System.Drawing.Color]::White)
    return @{ bmp = $bmp; g = $g }
}

function Save-TightPng($bmp, [string]$outPath, [int]$pad = 22) {
    $w = $bmp.Width; $h = $bmp.Height
    $rect = New-Object System.Drawing.Rectangle(0, 0, $w, $h)
    $data = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $stride = [Math]::Abs($data.Stride)
    $bytes = New-Object byte[] ($stride * $h)
    [System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $bytes, 0, $bytes.Length)
    $bmp.UnlockBits($data)

    $minX = $w; $minY = $h; $maxX = -1; $maxY = -1
    for ($y = 0; $y -lt $h; $y++) {
        $rowOff = $y * $stride
        for ($x = 0; $x -lt $w; $x++) {
            $i = $rowOff + $x * 4
            if ($bytes[$i] -lt 250 -or $bytes[$i + 1] -lt 250 -or $bytes[$i + 2] -lt 250) {
                if ($x -lt $minX) { $minX = $x }
                if ($x -gt $maxX) { $maxX = $x }
                if ($y -lt $minY) { $minY = $y }
                if ($y -gt $maxY) { $maxY = $y }
            }
        }
    }
    if ($maxX -lt $minX) { $bmp.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png); return }

    $cw = $maxX - $minX + 1
    $ch = $maxY - $minY + 1
    $outW = $cw + $pad * 2
    $outH = $ch + $pad * 2
    $outBmp = New-Object System.Drawing.Bitmap($outW, $outH, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $go = [System.Drawing.Graphics]::FromImage($outBmp)
    $go.Clear([System.Drawing.Color]::White)
    $go.DrawImage($bmp, (New-Object System.Drawing.Rectangle($pad, $pad, $cw, $ch)), (New-Object System.Drawing.Rectangle($minX, $minY, $cw, $ch)), [System.Drawing.GraphicsUnit]::Pixel)
    $go.Dispose()
    $outBmp.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $outBmp.Dispose()
}

function Save-UmlCanvas($c, [string]$name) {
    $path = Join-Path $outDir $name
    $c.g.Dispose()
    Save-TightPng $c.bmp $path 22
    $c.bmp.Dispose()
    Write-Host "Generated UML: $path"
}

function Draw-LabelPill($g, [string]$text, [float]$cx, [float]$cy, [float]$fontSize = 10.5, [bool]$bold = $false) {
    if (-not $text) { return }
    $style = if ($bold) { [System.Drawing.FontStyle]::Bold } else { [System.Drawing.FontStyle]::Regular }
    $f = New-Object System.Drawing.Font("Segoe UI", $fontSize, $style)
    $sz = $g.MeasureString($text, $f)
    $bg = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::White)
    $g.FillRectangle($bg, ($cx - $sz.Width / 2 - 4), ($cy - $sz.Height / 2 - 1), ($sz.Width + 8), ($sz.Height + 2))
    $g.DrawString($text, $f, [System.Drawing.Brushes]::Black, ($cx - $sz.Width / 2), ($cy - $sz.Height / 2))
    $f.Dispose(); $bg.Dispose()
}

function Draw-ArrowHeadOpen($g, $pen, [float]$x1, [float]$y1, [float]$x2, [float]$y2, [float]$len = 12, [float]$spread = 5.5) {
    $dx = $x2 - $x1; $dy = $y2 - $y1
    $dist = [Math]::Sqrt($dx * $dx + $dy * $dy)
    if ($dist -lt 0.001) { return }
    $ux = $dx / $dist; $uy = $dy / $dist
    $px = -$uy; $py = $ux
    $p1 = [System.Drawing.PointF]::new($x2 - $ux * $len + $px * $spread, $y2 - $uy * $len + $py * $spread)
    $p2 = [System.Drawing.PointF]::new($x2, $y2)
    $p3 = [System.Drawing.PointF]::new($x2 - $ux * $len - $px * $spread, $y2 - $uy * $len - $py * $spread)
    $sp = New-Object System.Drawing.Pen($pen.Color, $pen.Width)
    $g.DrawLines($sp, @($p1, $p2, $p3))
    $sp.Dispose()
}

function Draw-ArrowHeadFilled($g, [float]$x1, [float]$y1, [float]$x2, [float]$y2, [float]$len = 12, [float]$spread = 5.5) {
    $dx = $x2 - $x1; $dy = $y2 - $y1
    $dist = [Math]::Sqrt($dx * $dx + $dy * $dy)
    if ($dist -lt 0.001) { return }
    $ux = $dx / $dist; $uy = $dy / $dist
    $px = -$uy; $py = $ux
    $pts = @(
        [System.Drawing.PointF]::new($x2, $y2),
        [System.Drawing.PointF]::new($x2 - $ux * $len + $px * $spread, $y2 - $uy * $len + $py * $spread),
        [System.Drawing.PointF]::new($x2 - $ux * $len - $px * $spread, $y2 - $uy * $len - $py * $spread)
    )
    $g.FillPolygon([System.Drawing.Brushes]::Black, $pts)
}

function Draw-Polyline($g, $pen, [object[]]$pts) {
    for ($i = 0; $i -lt ($pts.Count - 1); $i++) {
        $g.DrawLine($pen, [float]$pts[$i][0], [float]$pts[$i][1], [float]$pts[$i+1][0], [float]$pts[$i+1][1])
    }
}

function Draw-UmlFrame($g, [float]$x, [float]$y, [float]$w, [float]$h, [string]$tag) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    $g.DrawRectangle($pn, $x, $y, $w, $h)
    $ft = New-Object System.Drawing.Font("Segoe UI", 11.5, [System.Drawing.FontStyle]::Bold)
    $sz = $g.MeasureString($tag, $ft)
    $pw = $sz.Width + 28; $ph = 34
    $pent = @(
        [System.Drawing.PointF]::new($x, $y),
        [System.Drawing.PointF]::new($x + $pw, $y),
        [System.Drawing.PointF]::new($x + $pw, $y + $ph - 9),
        [System.Drawing.PointF]::new($x + $pw - 11, $y + $ph),
        [System.Drawing.PointF]::new($x, $y + $ph)
    )
    $g.FillPolygon([System.Drawing.Brushes]::White, $pent)
    $g.DrawPolygon($pn, $pent)
    $g.DrawString($tag, $ft, [System.Drawing.Brushes]::Black, ($x + 10), ($y + 6))
    $pn.Dispose(); $ft.Dispose()
}

# ============================================================================
# 1. UML-USE-CASE.PNG — UML 2.5 Use Case Diagram (1700 x 1060)
# ============================================================================
$c = New-UmlCanvas 1700 1060
$g = $c.g

function Draw-Actor($g, [float]$cx, [float]$cy, [string]$label) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 2.0)
    $g.DrawEllipse($pn, ($cx - 14), ($cy - 44), 28, 28)
    $g.DrawLine($pn, $cx, ($cy - 16), $cx, ($cy + 14))
    $g.DrawLine($pn, ($cx - 20), ($cy - 5), ($cx + 20), ($cy - 5))
    $g.DrawLine($pn, $cx, ($cy + 14), ($cx - 16), ($cy + 40))
    $g.DrawLine($pn, $cx, ($cy + 14), ($cx + 16), ($cy + 40))
    $f = New-Object System.Drawing.Font("Segoe UI", 11.5, [System.Drawing.FontStyle]::Bold)
    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center
    $g.DrawString($label, $f, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new(($cx - 105), ($cy + 44), 210, 44)), $sf)
    $pn.Dispose(); $f.Dispose(); $sf.Dispose()
}

function Draw-UseCase($g, [float]$cx, [float]$cy, [float]$w, [float]$h, [string]$text) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    $g.FillEllipse([System.Drawing.Brushes]::White, ($cx - $w / 2), ($cy - $h / 2), $w, $h)
    $g.DrawEllipse($pn, ($cx - $w / 2), ($cy - $h / 2), $w, $h)
    $f = New-Object System.Drawing.Font("Segoe UI", 10.8, [System.Drawing.FontStyle]::Regular)
    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $g.DrawString($text, $f, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new(($cx - $w / 2 + 12), ($cy - $h / 2 + 6), ($w - 24), ($h - 12))), $sf)
    $pn.Dispose(); $f.Dispose(); $sf.Dispose()
}

function Draw-Comm($g, [float]$x1, [float]$y1, [float]$x2, [float]$y2) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
    $g.DrawLine($pn, $x1, $y1, $x2, $y2)
    Draw-ArrowHeadOpen $g $pn $x1 $y1 $x2 $y2 12 5.5
    $pn.Dispose()
}

function Draw-UCDep($g, [object[]]$pts, [string]$stereo, [float]$lx, [float]$ly) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.7)
    $pn.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash
    Draw-Polyline $g $pn $pts
    $n = $pts.Count
    Draw-ArrowHeadOpen $g $pn $pts[$n-2][0] $pts[$n-2][1] $pts[$n-1][0] $pts[$n-1][1] 12 5.5
    Draw-LabelPill $g $stereo $lx $ly 10.2
    $pn.Dispose()
}

# System boundary
$pnSys = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 2.2)
$g.DrawRectangle($pnSys, 315, 25, 1070, 1005)
$fSys = New-Object System.Drawing.Font("Segoe UI", 14.0, [System.Drawing.FontStyle]::Bold)
$sfSys = New-Object System.Drawing.StringFormat; $sfSys.Alignment = [System.Drawing.StringAlignment]::Center
$g.DrawString("Система AutoService", $fSys, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new(315, 36, 1070, 32)), $sfSys)
$pnSys.Dispose(); $fSys.Dispose(); $sfSys.Dispose()

# Actors (Left & Right)
Draw-Actor $g 135 280 "Клиент СТО"
Draw-Actor $g 135 585 "Мастер СТО"
Draw-Actor $g 135 775 "Администратор СТО"
Draw-Actor $g 135 940 "Таймер (Планировщик)"

Draw-Actor $g 1555 215 "Сервис NHTSA VIN API"
Draw-Actor $g 1555 690 "Шлюз Push-уведомлений"

# Coordinates for 11 Use Cases (2 columns inside system boundary)
$ucW = 335; $ucH = 74
$ucs = @{
    UC01 = @{ x = 570;  y = 115; txt = "UC-01`nРегистрация и вход" }
    UC02 = @{ x = 570;  y = 215; txt = "UC-02`nУправление гаражом" }
    UC03 = @{ x = 1135; y = 215; txt = "UC-03`nАвтозаполнение по VIN" }
    UC04 = @{ x = 1135; y = 325; txt = "UC-04`nРасчёт стоимости услуг" }
    UC05 = @{ x = 570;  y = 325; txt = "UC-05`nОнлайн-бронирование слота" }
    UC06 = @{ x = 1135; y = 435; txt = "UC-06`nПеренос или отмена записи" }
    UC09 = @{ x = 570;  y = 435; txt = "UC-09`nИстория ремонтов и JSON" }
    UC07 = @{ x = 570;  y = 600; txt = "UC-07`nВедение заказа в боксе" }
    UC08 = @{ x = 1135; y = 600; txt = "UC-08`nДоп. работы с фотоотчётом" }
    UC11 = @{ x = 570;  y = 775; txt = "UC-11`nТарифы, боксы и загрузка" }
    UC10 = @{ x = 1135; y = 940; txt = "UC-10`nНапоминания о плановом ТО" }
}

# Draw relationships first, then ovals over endpoints if needed (or exact edge coords)
$hw = $ucW / 2

# Client -> UC01, UC02, UC05, UC09 (direct arrows to left edge of ovals)
Draw-Comm $g 170 250 ($ucs.UC01.x - $hw) $ucs.UC01.y
Draw-Comm $g 170 272 ($ucs.UC02.x - $hw) $ucs.UC02.y
Draw-Comm $g 170 288 ($ucs.UC05.x - $hw) $ucs.UC05.y
Draw-Comm $g 170 308 ($ucs.UC09.x - $hw) $ucs.UC09.y
# Client -> UC04 routed cleanly through gap y=270
$pnC = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
$pUC04x = $ucs.UC04.x - $hw; $pUC04y = $ucs.UC04.y - 12
Draw-Polyline $g $pnC @(@(170,262), @(255,262), @(255,270), @(852,270), @($pUC04x, $pUC04y))
Draw-ArrowHeadOpen $g $pnC 852 270 $pUC04x $pUC04y 12 5.5
# Client -> UC08 routed cleanly through gap y=515
$pUC08x = $ucs.UC08.x - $hw + 12; $pUC08y = $ucs.UC08.y - 22
Draw-Polyline $g $pnC @(@(170,322), @(235,322), @(235,515), @(852,515), @($pUC08x, $pUC08y))
Draw-ArrowHeadOpen $g $pnC 852 515 $pUC08x $pUC08y 12 5.5
$pnC.Dispose()

# Master -> UC01, UC07, UC08
$pnM = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
$pUC01x = $ucs.UC01.x - $hw
Draw-Polyline $g $pnM @(@(170,560), @(268,560), @(268,132), @($pUC01x, 132))
Draw-ArrowHeadOpen $g $pnM 268 132 $pUC01x 132 12 5.5
Draw-Comm $g 170 585 ($ucs.UC07.x - $hw) $ucs.UC07.y
# Master -> UC08 routed cleanly below UC07 at y=675
$pUC08mx = $ucs.UC08.x - 40; $pUC08my = $ucs.UC08.y + 37
Draw-Polyline $g $pnM @(@(170,610), @(268,610), @(268,675), @($pUC08mx, 675), @($pUC08mx, $pUC08my))
Draw-ArrowHeadOpen $g $pnM $pUC08mx 675 $pUC08mx $pUC08my 12 5.5
$pnM.Dispose()

# Admin -> UC01 (along x=292) & UC11
$pnA = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
$pUC01ax = $ucs.UC01.x - $hw + 8
Draw-Polyline $g $pnA @(@(170,755), @(292,755), @(292,148), @($pUC01ax, 148))
Draw-ArrowHeadOpen $g $pnA 292 148 $pUC01ax 148 12 5.5
$pnA.Dispose()
Draw-Comm $g 170 775 ($ucs.UC11.x - $hw) $ucs.UC11.y

# Timer -> UC10
Draw-Comm $g 170 940 ($ucs.UC10.x - $hw) $ucs.UC10.y

# External systems
Draw-Comm $g ($ucs.UC03.x + $hw) $ucs.UC03.y 1515 215
$pnP = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
Draw-Polyline $g $pnP @(@(($ucs.UC07.x + 40), ($ucs.UC07.y + 37)), @(610, 715), @(1515, 700))
Draw-ArrowHeadOpen $g $pnP 610 715 1515 700 12 5.5
$pnP.Dispose()
Draw-Comm $g ($ucs.UC08.x + $hw) ($ucs.UC08.y + 10) 1515 685
Draw-Comm $g ($ucs.UC10.x + $hw) $ucs.UC10.y 1520 715

# Draw Use Case ovals
foreach ($k in $ucs.Keys) {
    $u = $ucs[$k]
    Draw-UseCase $g $u.x $u.y $ucW $ucH $u.txt
}

# Include / Extend dependencies between use cases (on top of lines cleanly)
# UC05 ..> UC04 <<include>>
Draw-UCDep $g @(@(($ucs.UC05.x + $hw), $ucs.UC05.y), @(($ucs.UC04.x - $hw), $ucs.UC04.y)) "«include»" 852 325
# UC03 ..> UC02 <<extend>>
Draw-UCDep $g @(@(($ucs.UC03.x - $hw), $ucs.UC03.y), @(($ucs.UC02.x + $hw), $ucs.UC02.y)) "«extend»" 852 215
# UC06 ..> UC05 <<extend>>
Draw-UCDep $g @(@(($ucs.UC06.x - $hw), $ucs.UC06.y), @(($ucs.UC05.x + $hw - 20), ($ucs.UC05.y + 32))) "«extend»" 852 396
# UC08 ..> UC07 <<extend>>
Draw-UCDep $g @(@(($ucs.UC08.x - $hw), $ucs.UC08.y), @(($ucs.UC07.x + $hw), $ucs.UC07.y)) "«extend»" 852 600

Save-UmlCanvas $c "uml-use-case.png"

# ============================================================================
# 2. UML-ACTIVITY-BOOKING.PNG — UML 2.5 Activity Diagram (1700 x 1180)
# ============================================================================
$c = New-UmlCanvas 1700 1180
$g = $c.g

function Draw-ActAction($g, [float]$cx, [float]$cy, [float]$w, [float]$h, [string]$text) {
    $x = $cx - $w / 2; $y = $cy - $h / 2
    $r = 16; $d = $r * 2
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $path.AddArc($x, $y, $d, $d, 180, 90)
    $path.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $path.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $path.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    $g.FillPath([System.Drawing.Brushes]::White, $path)
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    $g.DrawPath($pn, $path)
    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $f = New-Object System.Drawing.Font("Segoe UI", 10.8, [System.Drawing.FontStyle]::Regular)
    $g.DrawString($text, $f, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 6, $y + 4, $w - 12, $h - 8)), $sf)
    $path.Dispose(); $pn.Dispose(); $sf.Dispose(); $f.Dispose()
}

function Draw-Diamond($g, [float]$cx, [float]$cy, [float]$rw = 28, [float]$rh = 22) {
    $pts = @(
        [System.Drawing.PointF]::new($cx, $cy - $rh),
        [System.Drawing.PointF]::new($cx + $rw, $cy),
        [System.Drawing.PointF]::new($cx, $cy + $rh),
        [System.Drawing.PointF]::new($cx - $rw, $cy)
    )
    $g.FillPolygon([System.Drawing.Brushes]::White, $pts)
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    $g.DrawPolygon($pn, $pts)
    $pn.Dispose()
}

function Draw-Flow($g, [object[]]$pts, [string]$guard = "", [float]$gx = -1, [float]$gy = -1) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
    Draw-Polyline $g $pn $pts
    $n = $pts.Count
    Draw-ArrowHeadOpen $g $pn $pts[$n-2][0] $pts[$n-2][1] $pts[$n-1][0] $pts[$n-1][1] 11 5.0
    if ($guard -ne "") {
        Draw-LabelPill $g $guard $gx $gy 9.8
    }
    $pn.Dispose()
}

function Draw-UmlNote($g, [float]$x, [float]$y, [float]$w, [float]$h, [string]$text) {
    $fold = 16
    $pts = @(
        [System.Drawing.PointF]::new($x, $y),
        [System.Drawing.PointF]::new($x + $w - $fold, $y),
        [System.Drawing.PointF]::new($x + $w, $y + $fold),
        [System.Drawing.PointF]::new($x + $w, $y + $h),
        [System.Drawing.PointF]::new($x, $y + $h)
    )
    $g.FillPolygon([System.Drawing.Brushes]::White, $pts)
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.6)
    $g.DrawPolygon($pn, $pts)
    $g.DrawLines($pn, @(
        [System.Drawing.PointF]::new($x + $w - $fold, $y),
        [System.Drawing.PointF]::new($x + $w - $fold, $y + $fold),
        [System.Drawing.PointF]::new($x + $w, $y + $fold)
    ))
    $f = New-Object System.Drawing.Font("Segoe UI", 9.8, [System.Drawing.FontStyle]::Regular)
    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Near; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $g.DrawString($text, $f, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 10, $y + 4, $w - 22, $h - 8)), $sf)
    $pn.Dispose(); $f.Dispose(); $sf.Dispose()
}

Draw-UmlFrame $g 25 20 1650 1135 "activity Запись и обслуживание автомобиля в AutoService"

# Start node
$g.FillEllipse([System.Drawing.Brushes]::Black, 836, 70, 28, 28)

# Row 1: Input VIN
Draw-ActAction $g 850 155 290 52 "Ввод параметров авто и VIN"
Draw-Flow $g @(@(850,98), @(850,129))

# Decision NHTSA
Draw-Diamond $g 850 245
Draw-Flow $g @(@(850,181), @(850,223))

Draw-ActAction $g 520 315 300 54 "Автозаполнение марки и кузова`n(NHTSA VIN API)"
Draw-ActAction $g 1180 315 300 54 "Ручной ввод характеристик авто`n(fallback_manual)"
Draw-Flow $g @(@(822,245), @(520,245), @(520,288)) "[найдено в NHTSA]" 665 230
Draw-Flow $g @(@(878,245), @(1180,245), @(1180,288)) "[таймаут или ошибка]" 1030 230

# Merge
Draw-Diamond $g 850 385
Draw-Flow $g @(@(520,342), @(520,385), @(822,385))
Draw-Flow $g @(@(1180,342), @(1180,385), @(878,385))

# Select services & slot
Draw-ActAction $g 850 460 440 52 "Выбор услуг, расчёт стоимости (BYN) и слота"
Draw-Flow $g @(@(850,407), @(850,434))

# Decision slot free?
Draw-Diamond $g 850 545
Draw-Flow $g @(@(850,486), @(850,523))

Draw-ActAction $g 1280 545 310 54 "Отказ 409 Conflict`nи обновление сетки слотов"
Draw-Flow $g @(@(878,545), @(1125,545)) "[конфликт 23P01]" 995 528
# Final node for conflict branch
$pnEnd = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 2.0)
$g.DrawEllipse($pnEnd, 1515, 529, 32, 32)
$g.FillEllipse([System.Drawing.Brushes]::Black, 1521, 535, 20, 20)
Draw-Flow $g @(@(1435,545), @(1515,545))

# Scheduled -> Accepted -> Diagnostics
Draw-ActAction $g 850 635 380 50 "Фиксация заказа (Scheduled) и приём в бокс"
Draw-Flow $g @(@(850,567), @(850,610)) "[слот свободен]" 920 588

# Note attached to Scheduled
Draw-UmlNote $g 140 605 340 60 "Отмена или перенос доступны`nне позднее чем за 2 ч до начала слота"
$pnNote = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.5)
$pnNote.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash
$g.DrawLine($pnNote, 480, 635, 660, 635)
$pnNote.Dispose()

# Decision defects found?
Draw-Diamond $g 850 720
Draw-Flow $g @(@(850,660), @(850,698))

# Left branch: Defects found -> Fork bar -> 2 parallel actions -> Join bar -> Client decision
$g.FillRectangle([System.Drawing.Brushes]::Black, 210, 770, 460, 7)
Draw-Flow $g @(@(822,720), @(440,720), @(440,770)) "[выявлены дефекты]" 625 704

Draw-ActAction $g 310 835 235 54 "Сжатие и запись JPEG`nв MediaStorage"
Draw-ActAction $g 570 835 235 54 "Отправка Push-оповещения`nклиенту (FCM / APNs)"
Draw-Flow $g @(@(310,777), @(310,808))
Draw-Flow $g @(@(570,777), @(570,808))

$g.FillRectangle([System.Drawing.Brushes]::Black, 210, 895, 460, 7)
Draw-Flow $g @(@(310,862), @(310,895))
Draw-Flow $g @(@(570,862), @(570,895))

Draw-Diamond $g 440 945
Draw-Flow $g @(@(440,902), @(440,923))

Draw-ActAction $g 230 1015 240 50 "Пересчёт total_byn и аудит"
Draw-ActAction $g 650 1015 240 50 "Фиксация отказа в audit_log"
Draw-Flow $g @(@(412,945), @(230,945), @(230,990)) "[подтвердил]" 315 929
Draw-Flow $g @(@(468,945), @(650,945), @(650,990)) "[отклонил]" 560 929

Draw-Diamond $g 850 1015
Draw-Flow $g @(@(230,1040), @(230,1072), @(850,1072), @(850,1037))
Draw-Flow $g @(@(770,1015), @(822,1015))
# Right branch: no defects
Draw-Flow $g @(@(878,720), @(1010,720), @(1010,970), @(850,970), @(850,993)) "[дефектов нет]" 950 845

# Repair -> Ready -> Completed -> Fork -> End
Draw-ActAction $g 1310 745 360 52 "Выполнение ремонта (InProgress -> Ready)`nи закрытие заказа (Completed)"
Draw-Flow $g @(@(878,1015), @(1075,1015), @(1075,745), @(1130,745))

$g.FillRectangle([System.Drawing.Brushes]::Black, 1110, 825, 410, 7)
Draw-Flow $g @(@(1310,771), @(1310,825))

Draw-ActAction $g 1205 895 205 58 "Запись снимка в историю`n(SQLite sync)"
Draw-ActAction $g 1435 895 215 58 "Расчёт следующего ТО`n(+12 мес. / +10 000 км)"
Draw-Flow $g @(@(1205,832), @(1205,866))
Draw-Flow $g @(@(1435,832), @(1435,866))

$g.FillRectangle([System.Drawing.Brushes]::Black, 1110, 960, 410, 7)
Draw-Flow $g @(@(1205,924), @(1205,960))
Draw-Flow $g @(@(1435,924), @(1435,960))

# Final bullseye
$g.DrawEllipse($pnEnd, 1304, 1020, 32, 32)
$g.FillEllipse([System.Drawing.Brushes]::Black, 1310, 1026, 20, 20)
Draw-Flow $g @(@(1320,967), @(1320,1020))
$pnEnd.Dispose()

Save-UmlCanvas $c "uml-activity-booking.png"

# ============================================================================
# 3. STATE-ORDER.PNG — UML 2.5 State Machine Diagram with entry/do/exit (1700 x 650)
# ============================================================================
$c = New-UmlCanvas 1700 650
$g = $c.g

function Draw-UmlStateBox($g, [float]$x, [float]$y, [float]$w, [float]$h, [string]$name, [string]$behavior = "") {
    $r = 16; $d = $r * 2
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $path.AddArc($x, $y, $d, $d, 180, 90)
    $path.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $path.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $path.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    $g.FillPath([System.Drawing.Brushes]::White, $path)
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    $g.DrawPath($pn, $path)
    $sfC = New-Object System.Drawing.StringFormat; $sfC.Alignment = [System.Drawing.StringAlignment]::Center; $sfC.LineAlignment = [System.Drawing.StringAlignment]::Center
    $ft = New-Object System.Drawing.Font("Segoe UI", 12.0, [System.Drawing.FontStyle]::Bold)
    if ($behavior -ne "") {
        $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 4, $y + 4, $w - 8, 28)), $sfC)
        $g.DrawLine($pn, $x, ($y + 34), ($x + $w), ($y + 34))
        $fb = New-Object System.Drawing.Font("Consolas", 9.0, [System.Drawing.FontStyle]::Regular)
        $sfL = New-Object System.Drawing.StringFormat; $sfL.Alignment = [System.Drawing.StringAlignment]::Near; $sfL.LineAlignment = [System.Drawing.StringAlignment]::Center
        $g.DrawString($behavior, $fb, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 8, $y + 36, $w - 16, $h - 40)), $sfL)
        $fb.Dispose(); $sfL.Dispose()
    } else {
        $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 4, $y + 4, $w - 8, $h - 8)), $sfC)
    }
    $path.Dispose(); $pn.Dispose(); $sfC.Dispose(); $ft.Dispose()
}

function Draw-StateTrans($g, [object[]]$pts, [string]$label = "", [float]$lx = -1, [float]$ly = -1) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
    Draw-Polyline $g $pn $pts
    $n = $pts.Count
    Draw-ArrowHeadOpen $g $pn $pts[$n-2][0] $pts[$n-2][1] $pts[$n-1][0] $pts[$n-1][1] 11 5.0
    if ($label -ne "") {
        Draw-LabelPill $g $label $lx $ly 9.8
    }
    $pn.Dispose()
}

Draw-UmlFrame $g 20 20 1660 610 "state machine Жизненный цикл заказа (Order)"

$pnF = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 2.0)
# Initial pseudo-state
$g.FillEllipse([System.Drawing.Brushes]::Black, 48, 222, 26, 26)

# Top row y=195, h=84
Draw-StateTrans $g @(@(74,235), @(175,235)) "createOrder()" 125 212
Draw-StateTrans $g @(@(225,195), @(225,120), @(305,120), @(305,195)) "reschedule() [>= 2 ч] / updateSlot()" 265 96
Draw-StateTrans $g @(@(265,279), @(265,470)) "cancel() [>= 2 ч]" 332 375
Draw-StateTrans $g @(@(365,512), @(445,512))

Draw-StateTrans $g @(@(365,235), @(465,235)) "accept()" 415 212
Draw-StateTrans $g @(@(665,235), @(765,235)) "diagnose()" 715 212
Draw-StateTrans $g @(@(965,235), @(1065,235)) "startWork()" 1015 212
Draw-StateTrans $g @(@(1265,235), @(1365,235)) "finishWork()" 1315 212
Draw-StateTrans $g @(@(1555,235), @(1555,345), @(1495,345), @(1495,470)) "closeOrder()" 1435 395
Draw-StateTrans $g @(@(1365,516), @(1295,516))

Draw-StateTrans $g @(@(835,279), @(835,380), @(910,380), @(910,470)) "requestExtraWork()" 792 355
Draw-StateTrans $g @(@(1120,279), @(1120,470)) "requestExtraWork()" 1120 375
Draw-StateTrans $g @(@(1185,515), @(1225,515), @(1225,279)) "clientDecision()" 1265 395

# States
Draw-UmlStateBox $g 175 195 190 84 "Scheduled" "entry / lockSlot()"
Draw-UmlStateBox $g 465 195 200 84 "Accepted" "entry / bindBoxAndLog()"
Draw-UmlStateBox $g 765 195 200 84 "Diagnostics" "do / inspectVehicle()"
Draw-UmlStateBox $g 1065 195 200 84 "InProgress" "do / performRepair()"
Draw-UmlStateBox $g 1365 195 225 84 "Ready" "entry / sendReadyPush()"

Draw-UmlStateBox $g 165 470 200 84 "Cancelled" "entry / releaseSlot()"
$g.DrawEllipse($pnF, 445, 496, 32, 32)
$g.FillEllipse([System.Drawing.Brushes]::Black, 451, 502, 20, 20)

Draw-UmlStateBox $g 865 470 320 92 "ExtraWorkApproval" "entry / savePhotos(); sendPush()`nexit / logDecision()"

Draw-UmlStateBox $g 1365 470 265 92 "Completed" "entry / saveSnapshot();`n        updateReminder()"
$g.DrawEllipse($pnF, 1263, 500, 32, 32)
$g.FillEllipse([System.Drawing.Brushes]::Black, 1269, 506, 20, 20)

$pnF.Dispose()
Save-UmlCanvas $c "state-order.png"
Copy-Item (Join-Path $outDir "state-order.png") (Join-Path $outDir "uml-state-order.png") -Force

# ============================================================================
# Sequence Diagram Helper Functions (Strict UML 2.5: gates, balanced sync/reply, <<create>>, X destruction)
# ============================================================================
function Draw-SeqLifelineHeader($g, [float]$cx, [float]$topY, [float]$w, [float]$h, [string]$name) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    $g.FillRectangle([System.Drawing.Brushes]::White, ($cx - $w/2), $topY, $w, $h)
    $g.DrawRectangle($pn, ($cx - $w/2), $topY, $w, $h)
    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $f = New-Object System.Drawing.Font("Segoe UI", 11.2, [System.Drawing.FontStyle]::Bold)
    $g.DrawString($name, $f, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new(($cx - $w/2 + 4), ($topY + 2), ($w - 8), ($h - 4))), $sf)
    $pn.Dispose(); $sf.Dispose(); $f.Dispose()
}

function Draw-SeqAct($g, [float]$x, [float]$y1, [float]$y2) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.7)
    $g.FillRectangle([System.Drawing.Brushes]::White, ($x - 7), $y1, 14, ($y2 - $y1))
    $g.DrawRectangle($pn, ($x - 7), $y1, 14, ($y2 - $y1))
    $pn.Dispose()
}

function Draw-SeqMsg($g, [float]$x1, [float]$x2, [float]$y, [string]$label, [string]$kind = "sync", [float]$labelOffset = -15) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
    if ($kind -eq "reply" -or $kind -eq "create") { $pn.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash }
    $g.DrawLine($pn, $x1, $y, $x2, $y)
    if ($kind -eq "sync") {
        Draw-ArrowHeadFilled $g $x1 $y $x2 $y 11 5.0
    } else {
        Draw-ArrowHeadOpen $g $pn $x1 $y $x2 $y 11 5.0
    }
    $lx = ($x1 + $x2) / 2
    Draw-LabelPill $g $label $lx ($y + $labelOffset) 10.2
    $pn.Dispose()
}

function Draw-SeqDestruction($g, [float]$cx, [float]$cy) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 2.4)
    $g.DrawLine($pn, ($cx - 11), ($cy - 11), ($cx + 11), ($cy + 11))
    $g.DrawLine($pn, ($cx - 11), ($cy + 11), ($cx + 11), ($cy - 11))
    $pn.Dispose()
}

function Draw-SeqAlt($g, [float]$x, [float]$y, [float]$w, [float]$h, [float]$splitY, [string]$cond1, [string]$cond2) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
    $g.DrawRectangle($pn, $x, $y, $w, $h)
    $ft = New-Object System.Drawing.Font("Segoe UI", 10.5, [System.Drawing.FontStyle]::Bold)
    $pent = @(
        [System.Drawing.PointF]::new($x, $y),
        [System.Drawing.PointF]::new($x + 56, $y),
        [System.Drawing.PointF]::new($x + 56, $y + 20),
        [System.Drawing.PointF]::new($x + 46, $y + 28),
        [System.Drawing.PointF]::new($x, $y + 28)
    )
    $g.FillPolygon([System.Drawing.Brushes]::White, $pent)
    $g.DrawPolygon($pn, $pent)
    $g.DrawString("alt", $ft, [System.Drawing.Brushes]::Black, ($x + 12), ($y + 4))

    $fc = New-Object System.Drawing.Font("Segoe UI", 10.0, [System.Drawing.FontStyle]::Bold)
    Draw-LabelPill $g $cond1 ($x + 150) ($y + 16) 9.8 $true
    $pnDash = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.6)
    $pnDash.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash
    $g.DrawLine($pnDash, $x, $splitY, ($x + $w), $splitY)
    Draw-LabelPill $g $cond2 ($x + 150) ($splitY + 16) 9.8 $true

    $pn.Dispose(); $pnDash.Dispose(); $ft.Dispose(); $fc.Dispose()
}

# ============================================================================
# 4. UML-SEQ-BOOKING.PNG — UML 2.5 Sequence Diagram (1700 x 1060)
# ============================================================================
$c = New-UmlCanvas 1700 1060
$g = $c.g

$frameX = 30; $frameY = 20; $frameW = 1640; $frameH = 1015
Draw-UmlFrame $g $frameX $frameY $frameW $frameH "sd Онлайн-бронирование слота СТО"

$pnDash = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.6)
$pnDash.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash

$xCli = 225; $xVM = 550; $xAPI = 880; $xTx = 1210; $xDB = 1525

# Static lifelines
foreach ($x in @($xCli, $xVM, $xAPI, $xDB)) {
    $g.DrawLine($pnDash, $x, 118, $x, 1005)
}
# Dynamic lifeline :BookingTx (starts at <<create>> y=250, ends at X y=835)
$g.DrawLine($pnDash, $xTx, 274, $xTx, 835)

Draw-SeqLifelineHeader $g $xCli 70 190 48 ":Клиент"
Draw-SeqLifelineHeader $g $xVM  70 220 48 ":BookingViewModel"
Draw-SeqLifelineHeader $g $xAPI 70 190 48 ":Cloud API"
Draw-SeqLifelineHeader $g $xDB  70 190 48 ":PostgreSQL"

# Alt frame behind activations
Draw-SeqAlt $g 900 385 735 430 595 "[слот свободен]" "[конфликт (SQLSTATE 23P01)]"

# Activation bars
Draw-SeqAct $g $xCli 148 975
Draw-SeqAct $g $xVM  190 935
Draw-SeqAct $g $xAPI 230 895
Draw-SeqAct $g $xTx  288 785
Draw-SeqAct $g $xDB  325 362
Draw-SeqAct $g $xDB  440 478
Draw-SeqAct $g $xDB  508 545
Draw-SeqAct $g $xDB  645 682
Draw-SeqAct $g $xDB  712 748

# Dynamic object header for :BookingTx (drawn over lifeline at y=250)
Draw-SeqLifelineHeader $g $xTx 226 180 48 ":BookingTx"
# Destruction cross X at y=835
Draw-SeqDestruction $g $xTx 835

# Messages (strict gate-in, sync->reply balance, gate-out)
Draw-SeqMsg $g $frameX ($xCli - 7) 148 "1: bookSlot(slot, services)" "sync"
Draw-SeqMsg $g ($xCli + 7) ($xVM - 7) 190 "2: submitBooking()" "sync"
Draw-SeqMsg $g ($xVM + 7) ($xAPI - 7) 230 "3: POST /api/v1/orders" "sync"
Draw-SeqMsg $g ($xAPI + 7) ($xTx - 90) 250 "4: «create»" "create"
Draw-SeqMsg $g ($xTx + 7) ($xDB - 7) 325 "5: SELECT box FOR UPDATE" "sync"
Draw-SeqMsg $g ($xDB - 7) ($xTx + 7) 362 "6: boxLocked" "reply"

# Alt section 1
Draw-SeqMsg $g ($xTx + 7) ($xDB - 7) 440 "7: INSERT order + snapshots" "sync"
Draw-SeqMsg $g ($xDB - 7) ($xTx + 7) 478 "8: orderId = #1042" "reply"
Draw-SeqMsg $g ($xTx + 7) ($xDB - 7) 508 "9: COMMIT" "sync"
Draw-SeqMsg $g ($xDB - 7) ($xTx + 7) 545 "10: committed" "reply"
Draw-SeqMsg $g ($xTx - 7) ($xAPI + 7) 575 "11: TxResult(201, #1042)" "reply"

# Alt section 2
Draw-SeqMsg $g ($xTx + 7) ($xDB - 7) 645 "12: INSERT order" "sync"
Draw-SeqMsg $g ($xDB - 7) ($xTx + 7) 682 "13: error 23P01" "reply"
Draw-SeqMsg $g ($xTx + 7) ($xDB - 7) 712 "14: ROLLBACK" "sync"
Draw-SeqMsg $g ($xDB - 7) ($xTx + 7) 748 "15: rolledBack" "reply"
Draw-SeqMsg $g ($xTx - 7) ($xAPI + 7) 785 "16: TxResult(409 Conflict)" "reply"

# Return cascade closing all activations + exit gate
Draw-SeqMsg $g ($xAPI - 7) ($xVM + 7) 895 "17: HTTP 201 / 409 (JSON)" "reply"
Draw-SeqMsg $g ($xVM - 7) ($xCli + 7) 935 "18: updateBookingState()" "reply"
Draw-SeqMsg $g ($xCli - 7) $frameX 975 "19: bookingResult" "reply"

$pnDash.Dispose()
Save-UmlCanvas $c "uml-seq-booking.png"

# ============================================================================
# 5. UML-SEQ-EXTRA-WORK.PNG — UML 2.5 Sequence Diagram (1700 x 1140)
# ============================================================================
$c = New-UmlCanvas 1700 1180
$g = $c.g

$frameX = 25; $frameY = 20; $frameW = 1650; $frameH = 1135
Draw-UmlFrame $g $frameX $frameY $frameW $frameH "sd Согласование доп. работ с фотоотчётом"

$pnDash = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.6)
$pnDash.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash

$xMas = 215; $xAPI = 460; $xTask = 720; $xMed = 975; $xDB = 1215; $xPush = 1415; $xCli = 1585

foreach ($x in @($xMas, $xAPI, $xMed, $xDB, $xPush, $xCli)) {
    $g.DrawLine($pnDash, $x, 118, $x, 1125)
}
# Dynamic lifeline :PhotoUploadTask (created at y=220, destroyed at y=445)
$g.DrawLine($pnDash, $xTask, 244, $xTask, 445)

Draw-SeqLifelineHeader $g $xMas  70 160 48 ":Мастер"
Draw-SeqLifelineHeader $g $xAPI  70 175 48 ":Cloud API"
Draw-SeqLifelineHeader $g $xMed  70 185 48 ":MediaStorage"
Draw-SeqLifelineHeader $g $xDB   70 175 48 ":PostgreSQL"
Draw-SeqLifelineHeader $g $xPush 70 175 48 ":PushGateway"
Draw-SeqLifelineHeader $g $xCli  70 140 48 ":Клиент"

# Activations
Draw-SeqAct $g $xMas  148 1095
Draw-SeqAct $g $xAPI  186 645
Draw-SeqAct $g $xTask 260 398
Draw-SeqAct $g $xMed  298 350
Draw-SeqAct $g $xDB   490 535
Draw-SeqAct $g $xPush 575 612
Draw-SeqAct $g $xCli  612 1015
Draw-SeqAct $g $xAPI  705 855
Draw-SeqAct $g $xMed  745 805
Draw-SeqAct $g $xAPI  900 1015
Draw-SeqAct $g $xDB   938 980

# Dynamic object header + X destruction
Draw-SeqLifelineHeader $g $xTask 196 196 48 ":PhotoUploadTask"
Draw-SeqDestruction $g $xTask 445

# Messages
Draw-SeqMsg $g $frameX ($xMas - 7) 148 "1: initiateExtraWork(photos)" "sync"
Draw-SeqMsg $g ($xMas + 7) ($xAPI - 7) 186 "2: POST /extra-works (JPEG)" "sync"
Draw-SeqMsg $g ($xAPI + 7) ($xTask - 98) 220 "3: «create»" "create"
Draw-SeqMsg $g ($xTask + 7) ($xMed - 7) 298 "4: compressAndSave(<=500KB)" "sync"
Draw-SeqMsg $g ($xMed - 7) ($xTask + 7) 350 "5: storageKey, sha256" "reply"
Draw-SeqMsg $g ($xTask - 7) ($xAPI + 7) 398 "6: PhotoMeta" "reply"

Draw-SeqMsg $g ($xAPI + 7) ($xDB - 7) 490 "7: INSERT request + photo_meta" "sync"
Draw-SeqMsg $g ($xDB - 7) ($xAPI + 7) 535 "8: requestId" "reply"

Draw-SeqMsg $g ($xAPI + 7) ($xPush - 7) 575 "9: enqueuePush(requestId)" "async"
Draw-SeqMsg $g ($xPush + 7) ($xCli - 7) 612 "10: pushAlert(requestId)" "async"
Draw-SeqMsg $g ($xAPI - 7) ($xMas + 7) 645 "11: 201 Created (requestId)" "reply"

Draw-SeqMsg $g ($xCli - 7) ($xAPI + 7) 705 "12: GET /extra-works/{id}/photos" "sync"
Draw-SeqMsg $g ($xAPI + 7) ($xMed - 7) 745 "13: readPhoto(storageKey)" "sync"
Draw-SeqMsg $g ($xMed - 7) ($xAPI + 7) 805 "14: bytes JPEG" "reply"
Draw-SeqMsg $g ($xAPI + 7) ($xCli - 7) 855 "15: 200 image/jpeg" "reply"

Draw-SeqMsg $g ($xCli - 7) ($xAPI + 7) 900 "16: POST /decision (approve)" "sync"
Draw-SeqMsg $g ($xAPI + 7) ($xDB - 7) 938 "17: updateOrderTotal() + audit" "sync"
Draw-SeqMsg $g ($xDB - 7) ($xAPI + 7) 980 "18: updatedTotalByn" "reply"
Draw-SeqMsg $g ($xAPI + 7) ($xCli - 7) 1015 "19: 200 OK (OrderDto)" "reply"
Draw-SeqMsg $g ($xCli - 7) ($xMas + 7) 1055 "20: notifyDecision()" "async"
Draw-SeqMsg $g ($xMas - 7) $frameX 1095 "21: extraWorkResolved" "reply"

$pnDash.Dispose()
Save-UmlCanvas $c "uml-seq-extra-work.png"
