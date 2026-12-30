#nullable enable
using System;
using System.Diagnostics;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Input;
using Avalonia.Interactivity;
using Avalonia.Media;

namespace Fudimo_PVZModLoader_Launcher;

// 位于按钮底色和文字之间，不参与命中测试。只在按下后的短时间内请求重绘。
public sealed class ButtonRipple : Control
{
    private static readonly IBrush Blue = Brush.Parse("#392686CC");
    private static readonly IBrush Light = Brush.Parse("#35FFFFFF");
    private static readonly IPen BlueEdge = new Pen(Brush.Parse("#4A2686CC"));
    private static readonly IPen LightEdge = new Pen(Brush.Parse("#70FFFFFF"));
    private Button? owner;
    private Point origin;
    private long start;
    private bool pending;
    private double progress = 1;

    public ButtonRipple() => IsHitTestVisible = false;

    protected override void OnAttachedToVisualTree(VisualTreeAttachmentEventArgs e)
    {
        base.OnAttachedToVisualTree(e);
        if (TemplatedParent is not Button button) return;
        owner = button;
        button.AddHandler(PointerPressedEvent, OnPress, RoutingStrategies.Tunnel);
        button.AddHandler(KeyDownEvent, OnKey, RoutingStrategies.Tunnel);
    }

    protected override void OnDetachedFromVisualTree(VisualTreeAttachmentEventArgs e)
    {
        owner?.RemoveHandler(PointerPressedEvent, OnPress);
        owner?.RemoveHandler(KeyDownEvent, OnKey);
        owner = null;
        progress = 1;
        base.OnDetachedFromVisualTree(e);
    }

    private void OnPress(object? sender, PointerPressedEventArgs e)
    {
        if (e.GetCurrentPoint(this).Properties.PointerUpdateKind == PointerUpdateKind.LeftButtonPressed)
            Begin(e.GetPosition(this));
    }

    private void OnKey(object? sender, KeyEventArgs e)
    {
        if ((e.Key is Key.Space or Key.Enter) && owner?.IsPressed == false)
            Begin(new Rect(Bounds.Size).Center);
    }

    private void Begin(Point point)
    {
        if (owner?.IsEffectivelyEnabled != true || !IsEffectivelyVisible || TopLevel.GetTopLevel(this) is not { } root)
            return;
        var bounds = new Rect(Bounds.Size);
        origin = bounds.Contains(point) ? point : bounds.Center;
        start = Stopwatch.GetTimestamp();
        progress = 0;
        InvalidateVisual();
        if (pending) return; // 快速连点复用下一帧
        pending = true;
        root.RequestAnimationFrame(Frame);
    }

    private void Frame(TimeSpan _)
    {
        pending = false;
        if (progress >= 1 || owner == null || !IsEffectivelyVisible || TopLevel.GetTopLevel(this) is not { } root)
        {
            progress = 1;
            InvalidateVisual();
            return;
        }
        progress = Math.Min(1, Stopwatch.GetElapsedTime(start).TotalMilliseconds / 300);
        InvalidateVisual();
        if (progress >= 1) return;
        pending = true;
        root.RequestAnimationFrame(Frame);
    }

    public override void Render(DrawingContext context)
    {
        if (progress >= 1 || owner == null) return;
        double dx = Math.Max(origin.X, Bounds.Width - origin.X);
        double dy = Math.Max(origin.Y, Bounds.Height - origin.Y);
        double t = 1 - progress;
        double radius = 2 + Math.Sqrt(dx * dx + dy * dy) * (1 - t * t * t);
        bool light = owner.Classes.Contains("primary");
        using var clip = context.PushClip(new RoundedRect(new Rect(Bounds.Size), owner is CheckBox ? 13 : 3));
        using var fade = context.PushOpacity(1 - progress * progress);
        context.DrawEllipse(light ? Light : Blue, light ? LightEdge : BlueEdge, origin, radius, radius);
    }
}
