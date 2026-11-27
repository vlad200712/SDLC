# Clean headerless B&W UML 2.5 diagram generator + headerless color plan chart (1700 px wide, ~270 DPI)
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
    Write-Host "Generated UML/chart: $path"
}

function Draw-LabelPill($g, [string]$text, [float]$cx, [float]$cy, [float]$fontSize = 11.5, [bool]$bold = $false) {
    if (-not $text) { return }
    $style = if ($bold) { [System.Drawing.FontStyle]::Bold } else { [System.Drawing.FontStyle]::Regular }
    $f = New-Object System.Drawing.Font("Segoe UI", $fontSize, $style)
    $sz = $g.MeasureString($text, $f)
    $bg = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::White)
    $g.FillRectangle($bg, ($cx - $sz.Width / 2 - 4), ($cy - $sz.Height / 2 - 1), ($sz.Width + 8), ($sz.Height + 2))
    $g.DrawString($text, $f, [System.Drawing.Brushes]::Black, ($cx - $sz.Width / 2), ($cy - $sz.Height / 2))
    $f.Dispose(); $bg.Dispose()
}

function Draw-ArrowHeadOpen($g, $pen, [float]$x1, [float]$y1, [float]$x2, [float]$y2, [float]$len = 12, [float]$spread = 6) {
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

function Draw-ArrowHeadFilled($g, [float]$x1, [float]$y1, [float]$x2, [float]$y2, [float]$len = 13, [float]$spread = 6) {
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

function Draw-UmlPackage($g, [float]$x, [float]$y, [float]$w, [float]$h, [string]$name, [float]$tabW = 200) {
    $tabH = 30
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 2.0)
    $g.FillRectangle([System.Drawing.Brushes]::White, $x, $y, $tabW, $tabH)
    $g.DrawRectangle($pn, $x, $y, $tabW, $tabH)
    $g.FillRectangle([System.Drawing.Brushes]::White, $x, ($y + $tabH), $w, ($h - $tabH))
    $g.DrawRectangle($pn, $x, ($y + $tabH), $w, ($h - $tabH))
    $ft = New-Object System.Drawing.Font("Segoe UI", 12.5, [System.Drawing.FontStyle]::Bold)
    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x, $y, $tabW, $tabH)), $sf)
    $pn.Dispose(); $ft.Dispose(); $sf.Dispose()
}

function Draw-UmlComponent($g, [float]$x, [float]$y, [float]$w, [float]$h, [string]$name, [string]$stereotype = "«component»") {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    $g.FillRectangle([System.Drawing.Brushes]::White, $x, $y, $w, $h)
    $g.DrawRectangle($pn, $x, $y, $w, $h)

    # Standard UML 2 component icon in top-right corner
    $ix = $x + $w - 26; $iy = $y + 8
    $g.FillRectangle([System.Drawing.Brushes]::White, $ix, $iy, 16, 20)
    $g.DrawRectangle($pn, $ix, $iy, 16, 20)
    $g.FillRectangle([System.Drawing.Brushes]::White, ($ix - 5), ($iy + 3), 10, 5)
    $g.DrawRectangle($pn, ($ix - 5), ($iy + 3), 10, 5)
    $g.FillRectangle([System.Drawing.Brushes]::White, ($ix - 5), ($iy + 12), 10, 5)
    $g.DrawRectangle($pn, ($ix - 5), ($iy + 12), 10, 5)

    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $fs = New-Object System.Drawing.Font("Segoe UI", 10.5, [System.Drawing.FontStyle]::Italic)
    $ft = New-Object System.Drawing.Font("Segoe UI", 12.5, [System.Drawing.FontStyle]::Bold)
    $g.DrawString($stereotype, $fs, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new(($x + 6), ($y + 10), ($w - 36), 24)), $sf)
    $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new(($x + 6), ($y + 34), ($w - 12), ($h - 40))), $sf)
    $pn.Dispose(); $sf.Dispose(); $fs.Dispose(); $ft.Dispose()
}

function Draw-UmlDependency($g, [object[]]$pts, [string]$label = "", [float]$lx = -1, [float]$ly = -1) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
    $pn.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash
    Draw-Polyline $g $pn $pts
    $n = $pts.Count
    Draw-ArrowHeadOpen $g $pn $pts[$n-2][0] $pts[$n-2][1] $pts[$n-1][0] $pts[$n-1][1]
    if ($label -ne "") {
        if ($lx -lt 0) { $lx = ($pts[0][0] + $pts[$n-1][0]) / 2; $ly = ($pts[0][1] + $pts[$n-1][1]) / 2 }
        Draw-LabelPill $g $label $lx $ly 11.0
    }
    $pn.Dispose()
}

function Draw-UmlClass($g, [float]$x, [float]$y, [float]$w, [string]$name, [string[]]$attrs, [string]$stereotype = "") {
    $rowH = 23
    $hdrH = if ($stereotype -ne "") { 50 } else { 34 }
    $h = $hdrH + $attrs.Count * $rowH + 12
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    $g.FillRectangle([System.Drawing.Brushes]::White, $x, $y, $w, $h)
    $g.DrawRectangle($pn, $x, $y, $w, $h)
    $g.DrawLine($pn, $x, ($y + $hdrH), ($x + $w), ($y + $hdrH))

    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $ft = New-Object System.Drawing.Font("Segoe UI", 12.0, [System.Drawing.FontStyle]::Bold)
    if ($stereotype -ne "") {
        $fs = New-Object System.Drawing.Font("Segoe UI", 10.0, [System.Drawing.FontStyle]::Italic)
        $g.DrawString($stereotype, $fs, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x, ($y + 4), $w, 18)), $sf)
        $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x, ($y + 22), $w, 24)), $sf)
        $fs.Dispose()
    } else {
        $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x, ($y + 4), $w, 26)), $sf)
    }

    $fa = New-Object System.Drawing.Font("Consolas", 10.5, [System.Drawing.FontStyle]::Regular)
    $cy = $y + $hdrH + 6
    foreach ($at in $attrs) {
        $g.DrawString($at, $fa, [System.Drawing.Brushes]::Black, ($x + 10), $cy)
        $cy += $rowH
    }
    $pn.Dispose(); $sf.Dispose(); $ft.Dispose(); $fa.Dispose()
    return $h
}

function Draw-CompositionDiamond($g, [float]$x1, [float]$y1, [float]$x2, [float]$y2) {
    $dx = $x2 - $x1; $dy = $y2 - $y1
    $dist = [Math]::Sqrt($dx * $dx + $dy * $dy)
    if ($dist -lt 0.001) { return }
    $ux = $dx / $dist; $uy = $dy / $dist
    $px = -$uy; $py = $ux
    $pts = @(
        [System.Drawing.PointF]::new($x1, $y1),
        [System.Drawing.PointF]::new($x1 + $ux * 9 + $px * 5.5, $y1 + $uy * 9 + $py * 5.5),
        [System.Drawing.PointF]::new($x1 + $ux * 18, $y1 + $uy * 18),
        [System.Drawing.PointF]::new($x1 + $ux * 9 - $px * 5.5, $y1 + $uy * 9 - $py * 5.5)
    )
    $g.FillPolygon([System.Drawing.Brushes]::Black, $pts)
}

function Draw-UmlAssoc($g, [object[]]$pts, [string]$mult1, [float]$m1x, [float]$m1y, [string]$mult2, [float]$m2x, [float]$m2y, [bool]$compAtStart = $false) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
    Draw-Polyline $g $pn $pts
    if ($compAtStart) {
        Draw-CompositionDiamond $g $pts[0][0] $pts[0][1] $pts[1][0] $pts[1][1]
    }
    $fm = New-Object System.Drawing.Font("Segoe UI", 10.5, [System.Drawing.FontStyle]::Regular)
    if ($mult1 -ne "") { $g.DrawString($mult1, $fm, [System.Drawing.Brushes]::Black, $m1x, $m1y) }
    if ($mult2 -ne "") { $g.DrawString($mult2, $fm, [System.Drawing.Brushes]::Black, $m2x, $m2y) }
    $pn.Dispose(); $fm.Dispose()
}

function Draw-UmlNode3D($g, [float]$x, [float]$y, [float]$w, [float]$h, [float]$d, [string]$stereotype, [string]$name, [bool]$topHeader = $true) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    $topPts = @(
        [System.Drawing.PointF]::new($x, $y),
        [System.Drawing.PointF]::new($x + $d, $y - $d),
        [System.Drawing.PointF]::new($x + $w + $d, $y - $d),
        [System.Drawing.PointF]::new($x + $w, $y)
    )
    $rightPts = @(
        [System.Drawing.PointF]::new($x + $w, $y),
        [System.Drawing.PointF]::new($x + $w + $d, $y - $d),
        [System.Drawing.PointF]::new($x + $w + $d, $y + $h - $d),
        [System.Drawing.PointF]::new($x + $w, $y + $h)
    )
    $g.FillPolygon([System.Drawing.Brushes]::White, $topPts)
    $g.DrawPolygon($pn, $topPts)
    $g.FillPolygon([System.Drawing.Brushes]::White, $rightPts)
    $g.DrawPolygon($pn, $rightPts)
    $g.FillRectangle([System.Drawing.Brushes]::White, $x, $y, $w, $h)
    $g.DrawRectangle($pn, $x, $y, $w, $h)

    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $fs = New-Object System.Drawing.Font("Segoe UI", 10.5, [System.Drawing.FontStyle]::Italic)
    $ft = New-Object System.Drawing.Font("Segoe UI", 12.5, [System.Drawing.FontStyle]::Bold)
    if ($topHeader) {
        $g.DrawString($stereotype, $fs, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 6, $y + 8, $w - 12, 22)), $sf)
        $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 6, $y + 30, $w - 12, 26)), $sf)
    } else {
        $cy = $y + ($h - 48) / 2
        $g.DrawString($stereotype, $fs, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 6, $cy, $w - 12, 22)), $sf)
        $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 6, $cy + 22, $w - 12, 26)), $sf)
    }
    $pn.Dispose(); $sf.Dispose(); $fs.Dispose(); $ft.Dispose()
}

function Draw-UmlArtifact($g, [float]$x, [float]$y, [float]$w, [float]$h, [string]$name, [string]$stereotype = "«artifact»") {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.6)
    $g.FillRectangle([System.Drawing.Brushes]::White, $x, $y, $w, $h)
    $g.DrawRectangle($pn, $x, $y, $w, $h)
    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $fs = New-Object System.Drawing.Font("Segoe UI", 10.0, [System.Drawing.FontStyle]::Italic)
    $ft = New-Object System.Drawing.Font("Segoe UI", 11.5, [System.Drawing.FontStyle]::Bold)
    $g.DrawString($stereotype, $fs, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 4, $y + 6, $w - 8, 20)), $sf)
    $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 4, $y + 26, $w - 8, 26)), $sf)
    $pn.Dispose(); $sf.Dispose(); $fs.Dispose(); $ft.Dispose()
}

# ============================================================================
# 1. ARCH-COMPONENTS.PNG — UML 2.5 Component Diagram (1700 x 830)
# ============================================================================
$c = New-UmlCanvas 1700 830
$g = $c.g

# Left Package: AutoServiceClient
Draw-UmlPackage $g 30 25 405 510 "AutoServiceClient" 205
Draw-UmlComponent $g 70 85 325 85 "QML Views" "«component»"
Draw-UmlComponent $g 70 225 325 85 "ViewModels" "«component»"
Draw-UmlComponent $g 48 395 170 95 "SqliteCache" "«component»"
Draw-UmlComponent $g 245 395 170 95 "CloudApiClient" "«component»"

Draw-UmlDependency $g @(@(232,170), @(232,225)) "«use»" 268 197
Draw-UmlDependency $g @(@(133,310), @(133,395)) "«use»" 133 352
Draw-UmlDependency $g @(@(330,310), @(330,395)) "«use»" 330 352

# Shared library below Client
Draw-UmlComponent $g 70 645 325 95 "AutoServiceCore" "«library»"
Draw-UmlDependency $g @(@(232,535), @(232,645)) "«use»" 232 590

# Center Package: AutoServiceServer
Draw-UmlPackage $g 520 25 815 570 "AutoServiceServer" 220
Draw-UmlComponent $g 555 85 745 85 "REST API Gateway" "«component»"

Draw-UmlComponent $g 555 245 225 95 "Auth & Vehicle" "«component»"
Draw-UmlComponent $g 815 245 225 95 "Booking & Orders" "«component»"
Draw-UmlComponent $g 1075 245 225 95 "Media & Reminders" "«component»"

Draw-UmlDependency $g @(@(667,170), @(667,245)) "«use»" 667 207
Draw-UmlDependency $g @(@(927,170), @(927,245)) "«use»" 927 207
Draw-UmlDependency $g @(@(1187,170), @(1187,245)) "«use»" 1187 207

Draw-UmlComponent $g 585 435 285 95 "PgRepository" "«component»"
Draw-UmlComponent $g 980 435 285 95 "External Adapters" "«component»"

Draw-UmlDependency $g @(@(667,340), @(667,435))
Draw-UmlDependency $g @(@(890,340), @(890,388), @(775,388), @(775,435))
Draw-UmlDependency $g @(@(965,340), @(965,388), @(1060,388), @(1060,435))
Draw-UmlDependency $g @(@(1187,340), @(1187,435))

# Persistence & External Components
Draw-UmlComponent $g 585 670 285 95 "PostgreSQL 16" "«database»"
Draw-UmlComponent $g 980 670 285 95 "MediaStorage" "«storage»"
Draw-UmlComponent $g 1425 245 245 95 "NHTSA VIN API" "«external»"
Draw-UmlComponent $g 1425 435 245 95 "FCM / APNs" "«external»"

# External connections
Draw-UmlDependency $g @(@(415,442), @(478,442), @(478,127), @(555,127)) "«HTTPS»" 478 275
Draw-UmlDependency $g @(@(555,595), @(555,692), @(395,692)) "«use»" 478 692
Draw-UmlDependency $g @(@(727,530), @(727,670)) "«SQL»" 727 630
Draw-UmlDependency $g @(@(1122,530), @(1122,670)) "«FS»" 1122 630
Draw-UmlDependency $g @(@(1265,462), @(1365,462), @(1365,292), @(1425,292)) "«HTTPS»" 1365 375
Draw-UmlDependency $g @(@(1265,492), @(1425,492)) "«HTTPS»" 1355 492

Save-UmlCanvas $c "arch-components.png"

# ============================================================================
# 2. ER-DATABASE.PNG — UML 2.5 Class Diagram (1700 x 845)
# ============================================================================
$c = New-UmlCanvas 1700 845
$g = $c.g

$cw = 340
$hUser = Draw-UmlClass $g 65 25 $cw "User" @("- id : UUID", "- role : UserRole", "- fullName : String", "- phone : String", "- email : String")
$hVeh  = Draw-UmlClass $g 480 25 $cw "Vehicle" @("- id : UUID", "- vin : String", "- brand : String", "- model : String", "- mileageKm : Int")
$hOrd  = Draw-UmlClass $g 895 25 $cw "Order" @("- id : Long", "- slotStart : DateTime", "- slotEnd : DateTime", "- status : OrderStatus", "- totalByn : Decimal")
$hReq  = Draw-UmlClass $g 1310 25 $cw "AdditionalWorkRequest" @("- id : UUID", "- title : String", "- priceByn : Decimal", "- decision : Decision")

$hTok  = Draw-UmlClass $g 65 320 $cw "RefreshToken" @("- id : UUID", "- tokenHash : String", "- expiresAt : DateTime")
$hRem  = Draw-UmlClass $g 480 320 $cw "MaintenanceReminder" @("- id : UUID", "- intervalKm : Int", "- nextDueDate : Date", "- isEnabled : Boolean")
$hOSrv = Draw-UmlClass $g 895 320 $cw "OrderService" @("- serviceName : String", "- priceByn : Decimal", "- durationMin : Int")
$hPho  = Draw-UmlClass $g 1310 320 $cw "OrderPhoto" @("- id : UUID", "- storageKey : String", "- sizeBytes : Int")

$hAud  = Draw-UmlClass $g 65 605 $cw "AuditLog" @("- id : Long", "- action : String", "- targetEntity : String", "- createdAt : DateTime")
$hBox  = Draw-UmlClass $g 480 605 $cw "ServiceBox" @("- id : Int", "- number : Int", "- workStart : Time", "- workEnd : Time")
$hCat  = Draw-UmlClass $g 895 605 $cw "ServiceCatalog" @("- id : Int", "- code : String", "- name : String", "- basePriceByn : Decimal")
$hSql  = Draw-UmlClass $g 1310 605 $cw "OfflineCache" @("- vehicles : List", "- catalog : List", "- orderHistory : List") "«SQLite»"

# Associations (0 crossings)
Draw-UmlAssoc $g @(@(405,105), @(480,105)) "1" 415 82 "0..*" 446 82 $false
Draw-UmlAssoc $g @(@(235,(25+$hUser)), @(235,320)) "1" 244 198 "0..*" 244 292 $true
Draw-UmlAssoc $g @(@(65,105), @(26,105), @(26,685), @(65,685)) "1" 38 82 "0..*" 29 662 $false
Draw-UmlAssoc $g @(@(650,(25+$hVeh)), @(650,320)) "1" 658 198 "0..1" 658 292 $true
Draw-UmlAssoc $g @(@(820,105), @(895,105)) "1" 830 82 "0..*" 860 82 $false
Draw-UmlAssoc $g @(@(820,685), @(855,685), @(855,150), @(895,150)) "1" 828 662 "0..*" 860 128 $false
Draw-UmlAssoc $g @(@(1065,(25+$hOrd)), @(1065,320)) "1" 1074 198 "1..*" 1074 292 $true
Draw-UmlAssoc $g @(@(1065,605), @(1065,(320+$hOSrv))) "1" 1074 578 "0..*" 1074 475 $false
Draw-UmlAssoc $g @(@(1235,105), @(1310,105)) "1" 1255 82 "0..*" 1276 82 $true
Draw-UmlAssoc $g @(@(1480,(25+$hReq)), @(1480,320)) "1" 1488 175 "0..3" 1488 292 $true
Draw-UmlDependency $g @(@(1310,685), @(1235,685)) "«sync»" 1272 685

Save-UmlCanvas $c "er-database.png"

# ============================================================================
# 3. SEQ-BOOKING-EXTRA.PNG — UML 2.5 Sequence Diagram (1700 x 920)
# ============================================================================
$c = New-UmlCanvas 1700 920
$g = $c.g

$actors = @(
    @{ x = 155; name = ":Клиент 1" },
    @{ x = 435; name = ":Клиент 2" },
    @{ x = 715; name = ":Cloud API" },
    @{ x = 995; name = ":PostgreSQL" },
    @{ x = 1275; name = ":MediaStorage" },
    @{ x = 1545; name = ":Мастер" }
)

$pnSolid = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
$pnDash  = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.7)
$pnDash.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash
$sfC = New-Object System.Drawing.StringFormat; $sfC.Alignment = [System.Drawing.StringAlignment]::Center; $sfC.LineAlignment = [System.Drawing.StringAlignment]::Center
$fAct = New-Object System.Drawing.Font("Segoe UI", 12.0, [System.Drawing.FontStyle]::Bold)

foreach ($a in $actors) {
    $g.DrawLine($pnDash, $a.x, 72, $a.x, 900)
    $g.FillRectangle([System.Drawing.Brushes]::White, ($a.x - 102), 20, 204, 52)
    $g.DrawRectangle($pnSolid, ($a.x - 102), 20, 204, 52)
    $g.DrawString($a.name, $fAct, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new(($a.x - 100), 22, 200, 48)), $sfC)
}

function Draw-SeqFrame($g, [float]$x, [float]$y, [float]$w, [float]$h, [string]$tag) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
    $g.DrawRectangle($pn, $x, $y, $w, $h)
    $ft = New-Object System.Drawing.Font("Segoe UI", 11.0, [System.Drawing.FontStyle]::Bold)
    $sz = $g.MeasureString($tag, $ft)
    $pw = $sz.Width + 24; $ph = 30
    $pent = @(
        [System.Drawing.PointF]::new($x, $y),
        [System.Drawing.PointF]::new($x + $pw, $y),
        [System.Drawing.PointF]::new($x + $pw, $y + $ph - 8),
        [System.Drawing.PointF]::new($x + $pw - 10, $y + $ph),
        [System.Drawing.PointF]::new($x, $y + $ph)
    )
    $g.FillPolygon([System.Drawing.Brushes]::White, $pent)
    $g.DrawPolygon($pn, $pent)
    $g.DrawString($tag, $ft, [System.Drawing.Brushes]::Black, ($x + 8), ($y + 5))
    $pn.Dispose(); $ft.Dispose()
}

function Draw-Act($g, [float]$x, [float]$y1, [float]$y2) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.6)
    $g.FillRectangle([System.Drawing.Brushes]::White, ($x - 7), $y1, 14, ($y2 - $y1))
    $g.DrawRectangle($pn, ($x - 7), $y1, 14, ($y2 - $y1))
    $pn.Dispose()
}

function Draw-SeqMsg($g, [float]$x1, [float]$x2, [float]$y, [string]$label, [string]$kind = "sync") {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.8)
    if ($kind -eq "reply") { $pn.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash }
    $g.DrawLine($pn, $x1, $y, $x2, $y)
    if ($kind -eq "sync") {
        Draw-ArrowHeadFilled $g $x1 $y $x2 $y 12 5.5
    } else {
        Draw-ArrowHeadOpen $g $pn $x1 $y $x2 $y 12 5.5
    }
    $lx = ($x1 + $x2) / 2
    Draw-LabelPill $g $label $lx ($y - 16) 11.0
    $pn.Dispose()
}

Draw-SeqFrame $g 35 90 1630 375 "sd Бронирование слота"
Draw-SeqFrame $g 35 480 1630 420 "sd Доп. работы и фотоотчёт"

# Activation bars Frame 1
Draw-Act $g 155 148 310
Draw-Act $g 435 190 436
Draw-Act $g 715 148 436
Draw-Act $g 995 232 394

# Messages Frame 1
Draw-SeqMsg $g 162 708 148 "1: POST /orders (slot)" "sync"
Draw-SeqMsg $g 442 708 190 "2: POST /orders (slot)" "sync"
Draw-SeqMsg $g 722 988 232 "3: lockBox() + INSERT" "sync"
Draw-SeqMsg $g 988 722 272 "4: COMMIT (#1042)" "reply"
Draw-SeqMsg $g 708 162 310 "5: 201 Created" "reply"
Draw-SeqMsg $g 722 988 352 "6: INSERT order" "sync"
Draw-SeqMsg $g 988 722 394 "7: conflict (23P01)" "reply"
Draw-SeqMsg $g 708 442 436 "8: 409 Conflict" "reply"

# Activation bars Frame 2
Draw-Act $g 1545 538 660
Draw-Act $g 155  702 878
Draw-Act $g 715  538 878
Draw-Act $g 1275 578 742
Draw-Act $g 995  618 842

# Messages Frame 2
Draw-SeqMsg $g 1538 722 536 "9: createExtraWork(photos)" "sync"
Draw-SeqMsg $g 722 1268 576 "10: savePhotos(JPEG)" "sync"
Draw-SeqMsg $g 722 988 616 "11: insertRequest()" "sync"
Draw-SeqMsg $g 722 1538 656 "12: sendPush()" "async"
Draw-SeqMsg $g 162 708 696 "13: GET /photos/{id}" "sync"
Draw-SeqMsg $g 722 1268 734 "14: loadPhoto()" "sync"
Draw-SeqMsg $g 708 162 772 "15: 200 image/jpeg" "reply"
Draw-SeqMsg $g 162 708 806 "16: approveExtraWork()" "sync"
Draw-SeqMsg $g 722 988 844 "17: updateTotal() + audit" "sync"
Draw-SeqMsg $g 708 162 878 "18: 200 OK" "reply"

$pnSolid.Dispose(); $pnDash.Dispose(); $sfC.Dispose(); $fAct.Dispose()
Save-UmlCanvas $c "seq-booking-extra.png"

# ============================================================================
# 4. STATE-ORDER.PNG — UML 2.5 State Machine Diagram (1700 x 520)
# ============================================================================
$c = New-UmlCanvas 1700 520
$g = $c.g

function Draw-UmlState($g, [float]$x, [float]$y, [float]$w, [float]$h, [string]$name) {
    $r = 18; $d = $r * 2
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $path.AddArc($x, $y, $d, $d, 180, 90)
    $path.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $path.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $path.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    $g.FillPath([System.Drawing.Brushes]::White, $path)
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 2.0)
    $g.DrawPath($pn, $path)
    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $ft = New-Object System.Drawing.Font("Segoe UI", 13.5, [System.Drawing.FontStyle]::Bold)
    $g.DrawString($name, $ft, [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x + 4, $y + 4, $w - 8, $h - 8)), $sf)
    $path.Dispose(); $pn.Dispose(); $sf.Dispose(); $ft.Dispose()
}

function Draw-StateTrans($g, [object[]]$pts, [string]$label = "", [float]$lx = -1, [float]$ly = -1) {
    $pn = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)
    Draw-Polyline $g $pn $pts
    $n = $pts.Count
    Draw-ArrowHeadOpen $g $pn $pts[$n-2][0] $pts[$n-2][1] $pts[$n-1][0] $pts[$n-1][1]
    if ($label -ne "") {
        if ($lx -lt 0) { $lx = ($pts[0][0] + $pts[$n-1][0]) / 2; $ly = ($pts[0][1] + $pts[$n-1][1]) / 2 - 22 }
        Draw-LabelPill $g $label $lx $ly 10.5
    }
    $pn.Dispose()
}

$pnF = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 2.0)
# Initial pseudo-state
$g.FillEllipse([System.Drawing.Brushes]::Black, 26, 152, 28, 28)

# Transitions drawn first so labels never clip state box borders
Draw-StateTrans $g @(@(54,166), @(170,166)) "createOrder()" 112 140
Draw-StateTrans $g @(@(215,130), @(215,72), @(285,72), @(285,130)) "reschedule [>= 2 ч]" 250 50
Draw-StateTrans $g @(@(250,202), @(250,385)) "cancel [>= 2 ч]" 318 293
Draw-StateTrans $g @(@(330,421), @(405,421))

Draw-StateTrans $g @(@(330,166), @(430,166)) "accept()" 380 140
Draw-StateTrans $g @(@(580,166), @(680,166)) "diagnose()" 630 140
Draw-StateTrans $g @(@(835,166), @(935,166)) "startWork()" 885 140
Draw-StateTrans $g @(@(1090,166), @(1195,166)) "finishWork()" 1142 140
Draw-StateTrans $g @(@(1335,166), @(1440,166)) "closeOrder()" 1387 140
Draw-StateTrans $g @(@(1595,166), @(1648,166))

Draw-StateTrans $g @(@(757,202), @(757,300), @(830,300), @(830,385)) "requestExtraWork()" 730 278
Draw-StateTrans $g @(@(980,202), @(980,385)) "requestExtraWork()" 980 293
Draw-StateTrans $g @(@(1025,421), @(1080,421), @(1080,202)) "clientDecision()" 1145 310

# States top row (y=130, h=72)
Draw-UmlState $g 170 130 160 72 "Scheduled"
Draw-UmlState $g 430 130 150 72 "Accepted"
Draw-UmlState $g 680 130 155 72 "Diagnostics"
Draw-UmlState $g 935 130 155 72 "InProgress"
Draw-UmlState $g 1195 130 140 72 "Ready"
Draw-UmlState $g 1440 130 155 72 "Completed"

# Final bullseye top-right
$g.DrawEllipse($pnF, 1648, 150, 32, 32)
$g.FillEllipse([System.Drawing.Brushes]::Black, 1654, 156, 20, 20)

# Bottom row states
Draw-UmlState $g 170 385 160 72 "Cancelled"
$g.DrawEllipse($pnF, 405, 405, 32, 32)
$g.FillEllipse([System.Drawing.Brushes]::Black, 411, 411, 20, 20)

Draw-UmlState $g 780 385 245 72 "ExtraWorkApproval"

$pnF.Dispose()
Save-UmlCanvas $c "state-order.png"

# ============================================================================
# 5. DEPLOYMENT.PNG — UML 2.5 Deployment Diagram (1700 x 720)
# ============================================================================
$c = New-UmlCanvas 1700 720
$g = $c.g

# Left nodes (Clients)
Draw-UmlNode3D $g 30 50 345 270 14 "«device»" "Клиент / Мастер" $true
Draw-UmlArtifact $g 55 125 295 65 "AutoServiceClient (Qt Quick)" "«artifact»"
Draw-UmlArtifact $g 55 215 295 65 "SQLite Cache" "«artifact»"

Draw-UmlNode3D $g 30 420 345 190 14 "«device»" "ПК Администратора" $true
Draw-UmlArtifact $g 55 500 295 65 "AutoServiceClient (Desktop)" "«artifact»"

# Center Server Node (Docker Compose)
Draw-UmlNode3D $g 500 40 775 650 16 "«executionEnvironment»" "Сервер СТО (Docker Compose)" $true

Draw-UmlNode3D $g 540 140 230 110 10 "«container»" "nginx" $false
Draw-UmlNode3D $g 910 140 315 110 10 "«container»" "autoservice-api" $false
Draw-UmlNode3D $g 540 345 290 110 10 "«database»" "PostgreSQL 16" $false
Draw-UmlNode3D $g 935 345 290 110 10 "«storage»" "Media Volume" $false
Draw-UmlNode3D $g 655 550 470 100 10 "«container»" "backup-cron" $false

# Right External Nodes
Draw-UmlNode3D $g 1395 140 265 110 12 "«external»" "NHTSA VIN API" $false
Draw-UmlNode3D $g 1395 345 265 110 12 "«external»" "FCM / APNs" $false

# Communication paths (solid black UML associations)
$pnC = New-Object System.Drawing.Pen([System.Drawing.Color]::Black, 1.9)

# Client -> nginx (exit cleanly from 3D right edge x+w+d = 389)
Draw-Polyline $g $pnC @(@(389,185), @(540,185))
Draw-LabelPill $g "«HTTPS / TLS»" 452 185 11.0
Draw-Polyline $g $pnC @(@(389,515), @(455,515), @(455,220), @(540,220))
Draw-LabelPill $g "«HTTPS / TLS»" 455 370 11.0

# Internal server paths (connect cleanly outside 3D bevels)
Draw-Polyline $g $pnC @(@(780,195), @(910,195))
Draw-LabelPill $g "«HTTP»" 845 195 11.0

Draw-Polyline $g $pnC @(@(985,250), @(985,292), @(690,292), @(690,335))
Draw-LabelPill $g "«TCP:5432»" 838 292 11.0

Draw-Polyline $g $pnC @(@(1100,250), @(1100,335))
Draw-LabelPill $g "«FS»" 1100 292 11.0

Draw-Polyline $g $pnC @(@(685,455), @(685,498), @(795,498), @(795,540))
Draw-LabelPill $g "«pg_dump»" 720 498 10.5

Draw-Polyline $g $pnC @(@(1080,455), @(1080,498), @(995,498), @(995,540))
Draw-LabelPill $g "«rsync»" 1055 498 10.5

# Server -> External paths (exit cleanly from autoservice-api 3D right edge 1225+10 = 1235)
Draw-Polyline $g $pnC @(@(1235,195), @(1395,195))
Draw-LabelPill $g "«HTTPS»" 1338 195 11.0

Draw-Polyline $g $pnC @(@(1235,225), @(1338,225), @(1338,400), @(1395,400))
Draw-LabelPill $g "«HTTPS»" 1338 312 11.0

$pnC.Dispose()
Save-UmlCanvas $c "deployment.png"

# ============================================================================
# 6. PLANS-COMPARISON.PNG — Headerless Color Chart (1700 x 913)
# ============================================================================
function Draw-ChartRoundRect($g, $brush, $pen, [float]$x, [float]$y, [float]$w, [float]$h, [float]$r) {
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $r * 2
    $path.AddArc($x, $y, $d, $d, 180, 90)
    $path.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $path.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $path.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    if ($null -ne $brush) { $g.FillPath($brush, $path) }
    if ($null -ne $pen) { $g.DrawPath($pen, $path) }
    $path.Dispose()
}

$baseW = 1480.0; $baseH = 795.0
$sc = 1700.0 / $baseW
$chBmp = New-Object System.Drawing.Bitmap(1700, [int][Math]::Round($baseH * $sc))
$g = [System.Drawing.Graphics]::FromImage($chBmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$g.ScaleTransform([single]$sc, [single]$sc)
$g.Clear([System.Drawing.Color]::White)

$yOff = -54
$plans = @(
    @{
        title = "План v1 (Исходный, 1 Senior)"
        meta  = '6 итераций (12 нед.) | 368 ч | $12,880 | СРЫВ ДЕДЛАЙНА (+2 нед.)'
        statusColor = [System.Drawing.Color]::FromArgb(220, 38, 38)
        iters = @(
            @{ sr = "F01, F02 (64 ч)"; jr = "" },
            @{ sr = "F03, F04, F05 (68 ч)"; jr = "" },
            @{ sr = "F06, F09 (70 ч)"; jr = "" },
            @{ sr = "F07, F08, F13 (68 ч)"; jr = "" },
            @{ sr = "F10 (42ч), F11 (52 ч)"; jr = "" },
            @{ sr = "F12 PDF, F14 (46 ч)"; jr = "" }
        )
    },
    @{
        title = "План v2 (После Раунда 1, 1 Senior)"
        meta  = '5 итераций (10 нед.) | 316 ч | $11,060 | В СРОК (F10 упрощён, F12 -> v1.1)'
        statusColor = [System.Drawing.Color]::FromArgb(37, 99, 235)
        iters = @(
            @{ sr = "F01, F02 (64 ч)"; jr = "" },
            @{ sr = "F03, F04, F05 (68 ч)"; jr = "" },
            @{ sr = "F06, F09 (70 ч)"; jr = "" },
            @{ sr = "F07, F08, F14 (64 ч)"; jr = "" },
            @{ sr = "F10, F11, F13 (50 ч)"; jr = "" },
            @{ sr = ""; jr = "" }
        )
    },
    @{
        title = "План v2.5 (Раунд 2 без Junior, 1 Senior)"
        meta  = '6 итераций (12 нед.) | 376 ч | $13,160 | ОТКЛОНЁН (срыв срока, +$2,100)'
        statusColor = [System.Drawing.Color]::FromArgb(217, 119, 6)
        iters = @(
            @{ sr = "F01, F02 (64 ч)"; jr = "" },
            @{ sr = "F03, F04, F05 (68 ч)"; jr = "" },
            @{ sr = "F06, F09 (70 ч)"; jr = "" },
            @{ sr = "F07, F08, F15.1 (70 ч)"; jr = "" },
            @{ sr = "F15.2-3, F10, F11 (64ч)"; jr = "" },
            @{ sr = "F14, F16 ТО (40 ч)"; jr = "" }
        )
    },
    @{
        title = "План v3 (СОГЛАСОВАННЫЙ: Senior + Junior)"
        meta  = '5 итераций (10 нед.) | 278ч Sr + 150ч Jr | $11,530 | УТВЕРЖДЁН (+4.25% к v2)'
        statusColor = [System.Drawing.Color]::FromArgb(22, 163, 74)
        iters = @(
            @{ sr = "Sr: F01, F02 (64 ч)"; jr = "Jr: не подключён (0 ч)" },
            @{ sr = "Sr: F04, F05 + рев.8ч (56ч)"; jr = "Jr: F03 Гараж (24 ч)" },
            @{ sr = "Sr: F06, F09.1 + рев.6ч (60ч)"; jr = "Jr: F09.2, F14 (32 ч)" },
            @{ sr = "Sr: F07, F08.1, F15.1+6ч (66ч)"; jr = "Jr: F08.2, F15.2-3 (47 ч)" },
            @{ sr = "Sr: F10.1, F16.1+4ч (32ч)"; jr = "Jr: F10.2, F11, F16.2 (47ч)" },
            @{ sr = ""; jr = "" }
        )
    }
)

$leftCol = 320
$colW = 186
$startY = 104 + $yOff
$iterDates = @("Итер. 1 (23.11-04.12)", "Итер. 2 (07.12-18.12)", "Итер. 3 (21.12-01.01)", "Итер. 4 (04.01-15.01)", "Итер. 5 (18.01-29.01)", "Итер. 6 (01.02-12.02)")
for ($i = 0; $i -lt 6; $i++) {
    $x = $leftCol + $i * $colW
    $bg = if ($i -eq 5) { [System.Drawing.Color]::FromArgb(254, 226, 226) } else { [System.Drawing.Color]::FromArgb(241, 245, 249) }
    $g.FillRectangle((New-Object System.Drawing.SolidBrush($bg)), $x, (70 + $yOff), $colW - 4, 28)
    $g.DrawRectangle((New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(148, 163, 184), 1)), $x, (70 + $yOff), $colW - 4, 28)
    $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $g.DrawString($iterDates[$i], (New-Object System.Drawing.Font("Segoe UI", 8.8, [System.Drawing.FontStyle]::Bold)), [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new($x, (70 + $yOff), ($colW - 4), 28)), $sf)
    $sf.Dispose()
}

$y = $startY
for ($p = 0; $p -lt $plans.Count; $p++) {
    $pl = $plans[$p]
    $rowH = if ($p -eq 3) { 102 } else { 78 }
    $rowBg = if ($p -eq 3) { [System.Drawing.Color]::FromArgb(240, 253, 244) } else { [System.Drawing.Color]::White }
    $g.FillRectangle((New-Object System.Drawing.SolidBrush($rowBg)), 18, $y, 1442, $rowH)
    $g.DrawRectangle((New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(203, 213, 225), 1.2)), 18, $y, 1442, $rowH)

    $g.DrawString($pl.title, (New-Object System.Drawing.Font("Segoe UI", 10, [System.Drawing.FontStyle]::Bold)), (New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(15, 23, 42))), 26, $y + 10)
    $g.DrawString($pl.meta, (New-Object System.Drawing.Font("Segoe UI", 8.3, [System.Drawing.FontStyle]::Bold)), (New-Object System.Drawing.SolidBrush($pl.statusColor)), ([System.Drawing.RectangleF]::new(26, ($y + 32), 286, 56)))

    for ($i = 0; $i -lt 6; $i++) {
        $x = $leftCol + $i * $colW
        $it = $pl.iters[$i]
        if ($it.sr -ne "") {
            $bFill = if ($i -eq 5) { [System.Drawing.Color]::FromArgb(254, 202, 202) } elseif ($p -eq 3) { [System.Drawing.Color]::FromArgb(187, 247, 208) } else { [System.Drawing.Color]::FromArgb(219, 234, 254) }
            $bPen = if ($i -eq 5) { [System.Drawing.Color]::FromArgb(220, 38, 38) } elseif ($p -eq 3) { [System.Drawing.Color]::FromArgb(22, 163, 74) } else { [System.Drawing.Color]::FromArgb(59, 130, 246) }
            $bh = if ($p -eq 3) { 40 } else { 54 }
            Draw-ChartRoundRect $g (New-Object System.Drawing.SolidBrush($bFill)) (New-Object System.Drawing.Pen($bPen, 1.3)) ($x + 2) ($y + 10) ($colW - 10) $bh 5
            $sf = New-Object System.Drawing.StringFormat; $sf.Alignment = [System.Drawing.StringAlignment]::Center; $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
            $g.DrawString($it.sr, (New-Object System.Drawing.Font("Segoe UI", 8.2, [System.Drawing.FontStyle]::Bold)), [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new(($x + 4), ($y + 10), ($colW - 14), $bh)), $sf)
            if ($p -eq 3 -and $it.jr -ne "") {
                $jFill = if ($i -eq 0) { [System.Drawing.Color]::FromArgb(241, 245, 249) } else { [System.Drawing.Color]::FromArgb(254, 243, 199) }
                $jPen = if ($i -eq 0) { [System.Drawing.Color]::FromArgb(148, 163, 184) } else { [System.Drawing.Color]::FromArgb(217, 119, 6) }
                Draw-ChartRoundRect $g (New-Object System.Drawing.SolidBrush($jFill)) (New-Object System.Drawing.Pen($jPen, 1.3)) ($x + 2) ($y + 54) ($colW - 10) 38 5
                $g.DrawString($it.jr, (New-Object System.Drawing.Font("Segoe UI", 8.0, [System.Drawing.FontStyle]::Regular)), [System.Drawing.Brushes]::Black, ([System.Drawing.RectangleF]::new(($x + 4), ($y + 54), ($colW - 14), 38)), $sf)
            }
            $sf.Dispose()
        }
    }
    $y += $rowH + 10
}

$dlX = $leftCol + 5 * $colW - 4
$dlPen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(220, 38, 38), 2.8)
$dlPen.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash
$g.DrawLine($dlPen, $dlX, (66 + $yOff), $dlX, $y + 4)
$g.FillRectangle((New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(220, 38, 38))), $dlX - 74, $y + 4, 148, 22)
$g.DrawString("ДЕДЛАЙН: 29.01.2027", (New-Object System.Drawing.Font("Segoe UI", 8.5, [System.Drawing.FontStyle]::Bold)), [System.Drawing.Brushes]::White, $dlX - 66, $y + 7)

$chartY = 530 + $yOff
$g.DrawString("Сравнение итоговой стоимости ($) и трудозатрат по версиям плана", (New-Object System.Drawing.Font("Segoe UI", 11.5, [System.Drawing.FontStyle]::Bold)), (New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(15, 23, 42))), 24, $chartY)

$bars = @(
    @{ label = "План v1 (Исходный)`n12 нед., 1 Senior"; cost = 12880; srCost = 12880; jrCost = 0; note = '$12,880 (368 ч) – срыв срока'; col = [System.Drawing.Color]::FromArgb(239, 68, 68) },
    @{ label = "План v2 (После R1)`n10 нед., 1 Senior"; cost = 11060; srCost = 11060; jrCost = 0; note = '$11,060 (316 ч) – без F15/F16'; col = [System.Drawing.Color]::FromArgb(59, 130, 246) },
    @{ label = "План v2.5 (R2 без Jr)`n12 нед., 1 Senior"; cost = 13160; srCost = 13160; jrCost = 0; note = '$13,160 (376 ч) – срыв срока'; col = [System.Drawing.Color]::FromArgb(245, 158, 11) },
    @{ label = "План v3 (Согласованный)`n10 нед., Senior + Junior"; cost = 11530; srCost = 9730; jrCost = 1800; note = '$11,530 ($9,730 Sr + $1,800 Jr) – В СРОК!'; col = [System.Drawing.Color]::FromArgb(34, 197, 94) }
)

$maxCost = 14000.0
$barLeft = 240
$barMaxW = 820
$by = $chartY + 38
foreach ($b in $bars) {
    $g.DrawString($b.label, (New-Object System.Drawing.Font("Segoe UI", 9.2, [System.Drawing.FontStyle]::Bold)), (New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(30, 41, 59))), 24, $by + 4)
    $srW = [float](($b.srCost / $maxCost) * $barMaxW)
    $jrW = [float](($b.jrCost / $maxCost) * $barMaxW)
    $g.FillRectangle((New-Object System.Drawing.SolidBrush($b.col)), $barLeft, $by + 6, $srW, 34)
    if ($jrW -gt 0) {
        $g.FillRectangle((New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(234, 179, 8))), $barLeft + $srW, $by + 6, $jrW, 34)
    }
    $g.DrawString($b.note, (New-Object System.Drawing.Font("Segoe UI", 9.5, [System.Drawing.FontStyle]::Bold)), (New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(15, 23, 42))), $barLeft + $srW + $jrW + 12, $by + 13)
    $by += 58
}

$ceilX = $barLeft + [float]((11800.0 / $maxCost) * $barMaxW)
$ceilPen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(15, 23, 42), 2)
$ceilPen.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dot
$g.DrawLine($ceilPen, $ceilX, $chartY + 32, $ceilX, $by + 6)
$g.DrawString('Лимит бюджета Заказчика: $11,800', (New-Object System.Drawing.Font("Segoe UI", 9, [System.Drawing.FontStyle]::Bold)), (New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(15, 23, 42))), $ceilX - 105, $by + 10)

$g.Dispose()
Save-TightPng $chBmp (Join-Path $outDir "plans-comparison.png") 22
$chBmp.Dispose()
Write-Host "Generated headerless comparison chart: plans-comparison.png"
