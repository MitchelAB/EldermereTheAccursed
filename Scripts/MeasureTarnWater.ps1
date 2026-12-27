param([string]$Folder = "$PSScriptRoot/../Saved/Artifacts")
Add-Type -AssemblyName System.Drawing
$a=[Drawing.Bitmap]::FromFile((Resolve-Path "$Folder/TarnCurrentA.png"))
$b=[Drawing.Bitmap]::FromFile((Resolve-Path "$Folder/TarnCurrentB.png"))
try {
    if ($a.Width -ne 1920 -or $a.Height -ne 1080 -or $b.Width -ne 1920 -or $b.Height -ne 1080) {
        throw 'Expected two 1080p views'
    }
    # Compare reflections to a static rock face above. Keep grass and HUD out of the sample.
    foreach ($sample in @(@('Water',1290,586),@('Cliff',1290,300))) {
        $changed=0
        $sum=0
        for ($i=0;$i -lt 200;$i++) {
            for ($j=0;$j -lt 65;$j++) {
                $x=$sample[1]+$i
                $y=$sample[2]+$j
                $p=$a.GetPixel($x,$y)
                $q=$b.GetPixel($x,$y)
                $d=([Math]::Abs([int]$p.R-$q.R)+[Math]::Abs([int]$p.G-$q.G)+[Math]::Abs([int]$p.B-$q.B))/3
                if ($d -gt 3) {$changed++}
                $sum+=$d
            }
        }
        "{0} mean RGB change {1:N2} / 255, {2} of 13000 pixels above 3" -f $sample[0],($sum/13000),$changed
    }
} finally {
    $a.Dispose()
    $b.Dispose()
}
