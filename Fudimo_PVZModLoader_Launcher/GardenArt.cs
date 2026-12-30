#nullable enable
using System;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Avalonia.Platform;

namespace Fudimo_PVZModLoader_Launcher;

// 一张内置图集供虚拟列表和详情共用，刷新或切换排序不会重载贴图。
public class GardenIcon : Control
{
    private const int Tile = 20;
    private static readonly Bitmap Atlas = LoadAtlas();

    public static readonly StyledProperty<int> IndexProperty =
        AvaloniaProperty.Register<GardenIcon, int>(nameof(Index));

    public int Index { get => GetValue(IndexProperty); set => SetValue(IndexProperty, value); }

    static GardenIcon() => AffectsRender<GardenIcon>(IndexProperty);

    public GardenIcon() => RenderOptions.SetBitmapInterpolationMode(this, BitmapInterpolationMode.None);

    private static Bitmap LoadAtlas()
    {
        using var stream = AssetLoader.Open(new Uri("avares://Fudimo_PVZModLoader_Launcher/Assets/Specimens.png"));
        return new Bitmap(stream);
    }

    public override void Render(DrawingContext context)
    {
        int tile = Index;
        if ((uint)tile >= Atlas.PixelSize.Width / Tile) return;
        context.DrawImage(Atlas, new Rect(tile * Tile, 0, Tile, Tile), new Rect(Bounds.Size));
    }
}

// 阶梯边角保持固定像素宽度，拉伸控件时只延长直边。
public sealed class PixelFrame : Control
{
    public static readonly StyledProperty<IBrush?> EdgeProperty =
        AvaloniaProperty.Register<PixelFrame, IBrush?>(nameof(Edge));
    public static readonly StyledProperty<IBrush?> FillProperty =
        AvaloniaProperty.Register<PixelFrame, IBrush?>(nameof(Fill));
    public static readonly StyledProperty<int> DepthProperty =
        AvaloniaProperty.Register<PixelFrame, int>(nameof(Depth), 2);

    public IBrush? Edge { get => GetValue(EdgeProperty); set => SetValue(EdgeProperty, value); }
    public IBrush? Fill { get => GetValue(FillProperty); set => SetValue(FillProperty, value); }
    public int Depth { get => GetValue(DepthProperty); set => SetValue(DepthProperty, value); }

    private static readonly IBrush Glaze = Brush.Parse("#70FFFFFF");
    private static readonly IBrush Shade = Brush.Parse("#39215C98");

    static PixelFrame() => AffectsRender<PixelFrame>(EdgeProperty, FillProperty, DepthProperty);

    public override void Render(DrawingContext context)
    {
        double w = Bounds.Width, h = Bounds.Height;
        if (w < 14 || h < 14) return;
        int depth = Math.Clamp(Depth, 0, 6);
        int border = depth >= 3 ? 2 : 1;
        void Band(IBrush? brush, double x, double y, double width, double height)
        {
            if (brush != null && width > 0 && height > 0)
                context.FillRectangle(brush, new Rect(x, y, width, height));
        }
        void Panel(IBrush? brush, int inset)
        {
            Band(brush, 4, inset, w - 8, 2);
            Band(brush, inset + 2, inset + 2, w - 4 - inset * 2, 2);
            Band(brush, inset, inset + 4, w - 2 * inset, h - 8 - 2 * inset);
            Band(brush, inset + 2, h - inset - 4, w - 4 - inset * 2, 2);
            Band(brush, 4, h - inset - 2, w - 8, 2);
        }
        Panel(Edge, 0);
        Panel(Fill, border);
        Band(Glaze, 5, border, w - 10, 2);
        Band(Shade, 4, h - depth - border, w - 8, depth);
    }
}
