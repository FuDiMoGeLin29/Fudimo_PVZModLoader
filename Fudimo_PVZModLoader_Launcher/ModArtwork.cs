#nullable enable
using System;
using System.Globalization;
using System.IO;
using System.Threading;
using System.Threading.Tasks;
using Avalonia;
using Avalonia.Media;
using Avalonia.Media.Imaging;
using Avalonia.Platform;
using SkiaSharp;

namespace Fudimo_PVZModLoader_Launcher;

// 与游戏的 ModArtwork 使用同一套路径规则和上限。只读取本模组的文件或资源。
internal static class ModArtwork
{
    private const int MaxBytes = 8 * 1024 * 1024;

    private static byte[]? ReadBytes(ModCatalog.ModInfo mod, string name)
    {
        if (string.IsNullOrEmpty(name) || name.Length >= 260) return null;
        if (name[0] == '@')
        {
            if (mod.IsPack || !ushort.TryParse(name.AsSpan(1), NumberStyles.None, CultureInfo.InvariantCulture, out var id) || id == 0)
                return null;
            return ModMetadata.ReadResource(mod.DllPath, id, MaxBytes);
        }

        string? path = Path.GetDirectoryName(mod.DllPath);
        if (string.IsNullOrEmpty(path)) return null;
        foreach (string part in name.Split('/', '\\'))
        {
            if (part.Length == 0 || part[^1] is '.' or ' ' || part.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0)
                return null;
            path = Path.Combine(path, part);
            if ((File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0) return null;
        }

        using var file = File.OpenRead(path);
        long length = file.Length;
        if (length is < 8 or > MaxBytes) return null;
        byte[] data = new byte[(int)length];
        file.ReadExactly(data);
        return data;
    }

    internal static Bitmap? Load(ModCatalog.ModInfo mod, bool cover)
    {
        try
        {
            var bytes = ReadBytes(mod, cover ? mod.ModCover : mod.ModIcon);
            if (bytes == null) return null;
            using var data = SKData.CreateCopy(bytes);
            using var codec = SKCodec.Create(data);
            if (codec == null || codec.EncodedFormat is not (SKEncodedImageFormat.Png or SKEncodedImageFormat.Jpeg))
                return null;
            int w = codec.Info.Width, h = codec.Info.Height;
            if (w is <= 0 or > 4096 || h is <= 0 or > 4096 || w * h > 8 * 1024 * 1024) return null;

            using var image = new SKBitmap(w, h, SKColorType.Bgra8888, SKAlphaType.Premul);
            if (codec.GetPixels(image.Info, image.GetPixels()) != SKCodecResult.Success) return null;
            double scale = Math.Min((cover ? 1024.0 : 96.0) / w, (cover ? 352.0 : 96.0) / h);
            using var small = scale >= 1 ? null : image.Resize(
                new SKImageInfo(Math.Max(1, (int)Math.Round(w * scale)), Math.Max(1, (int)Math.Round(h * scale)),
                    SKColorType.Bgra8888, SKAlphaType.Premul),
                new SKSamplingOptions(SKFilterMode.Linear, SKMipmapMode.Linear));
            var source = scale >= 1 ? image : small;
            if (source == null) return null;
            return new Bitmap(PixelFormat.Bgra8888, AlphaFormat.Premul, source.GetPixels(),
                new PixelSize(source.Width, source.Height), new Vector(96, 96), source.RowBytes);
        }
        catch (Exception e) when (e is IOException or InvalidDataException or UnauthorizedAccessException
            or ArgumentException or NotSupportedException or OverflowException)
        {
            return null;
        }
    }
}

// 只为当前可见的列表项和详情解码。列表复用控件时，旧请求不能覆盖新模组。
public sealed class ModPicture : GardenIcon
{
    private static readonly SemaphoreSlim Decoder = new(1);
    private Bitmap? picture;
    private int generation;
    private bool attached;

    public bool IsCover { get; set; }
    internal bool HasPicture => picture != null;

    public ModPicture() => Index = 2;

    protected override void OnDataContextChanged(EventArgs e)
    {
        base.OnDataContextChanged(e);
        if (attached) RefreshPicture();
    }

    protected override void OnAttachedToVisualTree(VisualTreeAttachmentEventArgs e)
    {
        base.OnAttachedToVisualTree(e);
        attached = true;
        RefreshPicture();
    }

    protected override void OnDetachedFromVisualTree(VisualTreeAttachmentEventArgs e)
    {
        attached = false;
        ClearPicture();
        base.OnDetachedFromVisualTree(e);
    }

    private void ClearPicture()
    {
        generation++;
        picture?.Dispose();
        picture = null;
        if (IsCover) IsVisible = false;
        InvalidateVisual();
    }

    private void RefreshPicture()
    {
        ClearPicture();
        if (DataContext is ModCatalog.ModInfo mod && !string.IsNullOrEmpty(IsCover ? mod.ModCover : mod.ModIcon))
            _ = LoadPicture(mod, IsCover, generation);
    }

    private async Task LoadPicture(ModCatalog.ModInfo mod, bool cover, int request)
    {
        await Decoder.WaitAsync();
        try
        {
            if (request != generation) return;
            var bitmap = await Task.Run(() => ModArtwork.Load(mod, cover));
            if (request != generation)
            {
                bitmap?.Dispose();
                return;
            }
            picture = bitmap;
            if (cover) IsVisible = bitmap != null;
            InvalidateVisual();
        }
        finally
        {
            Decoder.Release();
        }
    }

    public override void Render(DrawingContext context)
    {
        if (picture == null)
        {
            if (!IsCover) base.Render(context);
            return;
        }
        var src = picture.Size;
        var size = src * Math.Min(Bounds.Width / src.Width, Bounds.Height / src.Height);
        context.DrawImage(picture, new Rect(src), new Rect(Bounds.Size).CenterRect(new Rect(size)));
    }
}
