# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
param(
    [Parameter(Mandatory = $true)] [string] $CaptureDirectory,
    [string] $Output
)

# Compare adjacent fixed-pose PNGs in the same pixel regions at matched projection.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Linq;

public static class BoingPngMetrics
{
    // Rec.709 luma weights applied to encoded PNG samples, in 8-bit code values.
    private static double Luma(Color pixel)
    {
        return 0.2126 * pixel.R + 0.7152 * pixel.G + 0.0722 * pixel.B;
    }

    // Return adjacent-pair mean absolute luma difference, mean luma, and red excess.
    public static double[] Compare(string[] files, int left, int top, int width, int height)
    {
        var images = files.Select(path => new Bitmap(path)).ToArray();
        try
        {
            double difference = 0;
            double brightness = 0;
            double redExcess = 0;
            for (int index = 0; index < images.Length; index++)
            {
                for (int y = top; y < top + height; y++)
                {
                    for (int x = left; x < left + width; x++)
                    {
                        Color pixel = images[index].GetPixel(x, y);
                        double luma = Luma(pixel);
                        brightness += luma;
                        redExcess += pixel.R - 0.5 * (pixel.G + pixel.B);
                        if (index > 0)
                            difference += Math.Abs(luma - Luma(images[index - 1].GetPixel(x, y)));
                    }
                }
            }
            int area = width * height;
            return new[] { difference / (area * (images.Length - 1)),
                brightness / (area * images.Length), redExcess / (area * images.Length) };
        }
        finally
        {
            foreach (Bitmap image in images)
                image.Dispose();
        }
    }
}
'@
$regions = [ordered]@{
    floor_shadow = @(794, 819, 72, 59)
    back_wall = @(1055, 427, 72, 53)
    side_wall = @(1300, 431, 48, 59)
    sphere = @(867, 672, 45, 45)
    floor_reflection = @(877, 902, 54, 51)
}
$found = Get-ChildItem -LiteralPath $CaptureDirectory -File -Filter '*.png' |
    Where-Object Name -Match '^(?<label>[a-z-]+)-(?<width>1920|3840)x(?<height>1080|2160)-\d\d\.png$' |
    Group-Object { $_.BaseName -replace '-\d\d$','' }
$studies = [ordered]@{}
foreach ($study in $found) {
    $captures = @($study.Group | Sort-Object Name)
    if ($captures.Count -lt 3) { continue }
    $scale = if ($study.Name -match '3840x2160') { 2 } else { 1 }
    $details = [ordered]@{}
    foreach ($name in $regions.Keys) {
        $rect = @($regions[$name] | ForEach-Object { $_ * $scale })
        $results = [BoingPngMetrics]::Compare([string[]]$captures.FullName, $rect[0], $rect[1], $rect[2], $rect[3])
        $details[$name] = @{
            rect = $rect; adjacent_luma_mae = $results[0];
            mean_luma = $results[1]; mean_red_excess = $results[2]
        }
    }
    $studies[$study.Name] = @{frames=$captures.Count; pairs=$captures.Count-1; regions=$details}
}
$report = $studies | ConvertTo-Json -Depth 8
if ($Output) { $report | Set-Content -LiteralPath $Output -Encoding UTF8 }
$report

