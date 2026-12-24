// Offline level renderer. Cells.cpp exports the loader's actual cell corners, in world pixels.
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;

class Terraces
{
    class Cell
    {
        public int X, Y, R, W, H;
        public Cell(int[] a) { X = a[0]; Y = a[1]; R = a[2]; W = a[3]; H = a[4]; }
        public float At(int dx) { return Y + (R-Y) * dx / (float)W; }
    }
    static int[] Values(string s) { return Array.ConvertAll(s.Split(' '), int.Parse); }
    static Graphics g;
    static Random rng = new Random(1051);
    static Color C(int hex, int alpha = 255) { return Color.FromArgb(alpha, Color.FromArgb(hex)); }
    static void Dot(int color, int x, int y, int w, int h, int alpha = 255)
    {
        using (Brush b = new SolidBrush(C(color,alpha))) g.FillEllipse(b,x,y,w,h);
    }
    static void Line(int color, float width, float x, float y, float xx, float yy, int alpha = 255)
    {
        using (Pen p = new Pen(C(color,alpha), width)) g.DrawLine(p,x,y,xx,yy);
    }
    static void Fill(int color, int x, float y, int w, float h, int alpha = 255)
    {
        using (Brush b = new SolidBrush(C(color,alpha))) g.FillRectangle(b,x,y,w,h);
    }
    static void Shrub(int x, int y)
    {
        int r = rng.Next(17,38);
        Dot(0x142d2b,x-r-3,y-r+4,2*r+8,2*r+8,120);
        Dot(0x1c5034,x-r,y-r,2*r,2*r);
        for (int i=0;i<12;i++)
        {
            int xx=x+rng.Next(-r,r/2), yy=y+rng.Next(-r,r/2);
            int w=rng.Next(13,29);
            Dot(0x205931,xx,yy+3,w,w-3);
            Dot(0x3d822f,xx,yy,w,w-4);
            Dot(0x75a930,xx+2,yy,w-5,w/2);
            Dot(0xc1d749,xx+5,yy+1,6,3,160);
        }
        if (rng.Next(4)!=0) return;
        for (int i=0;i<5;i++)
            Dot(0xffefbf,x-4+(int)(5*Math.Cos(i*1.257)),y-4+(int)(5*Math.Sin(i*1.257)),8,8);
        Dot(0xffa223,x-3,y-3,6,6);
    }
    static void Pathway(int x)
    {
        Fill(0x655642,x-3,-90,151,1110);
        for (int i=-2; i<20; i++) for(int j=0;j<2;j++)
        {
            int y=56*i, a=x+j*73;
            int c=rng.Next(3)==0 ? 0xd4b879 : 0xdec688;
            Fill(0x957450,a,y,72,55);
            Fill(c,a+1,y+1,70,50);
            Line(0xf6e4ac,3,a+3,y+3,a+68,y+3);
            for (int k=0;k<14;k++) Dot(0x997648,a+rng.Next(64),y+rng.Next(49),rng.Next(2,6),3,55);
            if(rng.Next(5)==0)
            {
                Line(0xb19768,2,a+1,y+9,a+14,y+21);
                Line(0xb19768,2,a+14,y+21,a+11,y+27);
            }
        }
    }
    // The face is scenery only. No planting rectangle extends down to the next terrace.
    static void Face(Cell c, Cell below)
    {
        for(int i=0;i<c.W;i++)
        {
            float y=c.At(i)+c.H, bottom=below==null ? y+42 : below.At(i);
            if(bottom<=y) continue;
            Line(0x3a2b26,2,c.X+i,y,c.X+i,bottom+2);
            int col=(c.X+i)/32;
            for(int j=0; y+j<bottom-1; j+=17)
            {
                int k=(c.X+i+(j/17%2)*16)%32;
                int fill=k<2 ? 0x503d2f : (col+j)%3==0 ? 0x997051 : 0xae8360;
                float end=Math.Min(y+j+16,bottom);
                Line(fill,1.5f,c.X+i,y+j+1,c.X+i,end);
                if(k>1) Line(0xe7be80,1,c.X+i,y+j+1,c.X+i,y+j+2);
                if(rng.Next(5)==0) Dot(0x694737,c.X+i,(int)(y+j)+4,3,2,115);
            }
            Line(0x192d16,2,c.X+i,y,c.X+i,Math.Min(bottom,y+9),125);
        }
    }
    static void Turf(Cell c, Bitmap texture, int col, int row, int cols, int rows)
    {
        float tw=(float)texture.Width/cols, th=(float)texture.Height/rows;
        var uv=new RectangleF(col*tw+1,row*th+1,tw-2,th-2);
        PointF[] p={new PointF(c.X,c.Y),new PointF(c.X+c.W+1,c.R),new PointF(c.X,c.Y+c.H+1)};
        g.DrawImage(texture,p,uv,GraphicsUnit.Pixel);
        // Soft light distinguishes uphill from downhill without hiding the grass pattern.
        int dy=c.R-c.Y;
        if(dy!=0) using(Brush b=new SolidBrush(dy<0 ? C(0xffec77,36) : C(0x123b32,50)))
            g.FillPolygon(b,new PointF[]{p[0],p[1],new PointF(c.X+c.W,c.R+c.H),p[2]});
        Line(0x3a7020,1,c.X,c.Y,c.X+c.W,c.R,80);
        Line(0x3a7020,1,c.X,c.Y,c.X,c.Y+c.H,66);
    }
    static void Lip(Cell c, bool front)
    {
        int h=front ? c.H : 0;
        Line(0x254324,6,c.X,c.Y+h,c.X+c.W,c.R+h);
        Line(0xc3df40,3,c.X,c.Y+h-2,c.X+c.W,c.R+h-2);
        for(int i=0;i<c.W;i+=3)
        {
            int x=c.X+i, y=(int)c.At(i)+h;
            int d=front ? 1 : -1, l=rng.Next(2,8);
            Line(0x295a25,3,x,y,x+2,y+d*l);
            Line(rng.Next(3)==0 ? 0xa4cb29 : 0x70ad21,2,x,y-d*3,x+2,y+d*(l-2));
        }
    }
    static void Edge(int x, int y, int height, int dir)
    {
        for(int k=1;k<17;k++)
            Line(0x173a25,2,x+k*dir,y,x+k*dir,y+height,110-6*k);
        Fill(0x3c3829,x-4,y,9,height);
        for(int i=0;i<height;i+=25)
        {
            Fill(0xbfa075,x-3,y+i,7,Math.Min(23,height-i));
            Fill(0xfce4aa,x-2,y+i,2,Math.Min(21,height-i));
        }
        for(int i=0;i<height;i+=4)
            Line(0x659c20,3,x-4*dir,y+i,x-7*dir,y+i+3);
    }
    public static void Main(string[] args)
    {
        string[] data=File.ReadAllLines(args[0]);
        int[] size=Values(data[0]);
        int w=size[0], h=size[1], cols=size[2], rows=size[3];
        Cell[,] cells=new Cell[cols,rows];
        for(int i=0;i<rows*cols;i++) cells[i%cols,i/cols]=new Cell(Values(data[i+1]));
        using(var texture=new Bitmap(args[1]))
        using(var field=new Bitmap(w+520,h+160,PixelFormat.Format24bppRgb))
        {
            using(g=Graphics.FromImage(field))
            {
                g.SmoothingMode=SmoothingMode.AntiAlias;
                g.InterpolationMode=InterpolationMode.HighQualityBilinear;
                g.TranslateTransform(260,80);
                g.Clear(C(0x3b722e));
                for (int y=-80;y<h+100;y+=26)
                    for(int x=-260;x<w+280;x+=32)
                        if(x<0||x>w||y<120||y>h-120) Shrub(x+rng.Next(20),y+rng.Next(20));
                Pathway(-148);
                Pathway(w+2);
                for (int y=-80;y<h+120;y+=24) { Shrub(-175,y); Shrub(w+177,y); }
                for(int row=0;row<rows;row++) for(int col=0;col<cols;col++)
                {
                    var c=cells[col,row];
                    Cell below=row==rows-1?null:cells[col,row+1];
                    Face(c,below);
                    Turf(c,texture,col,row,cols,rows);
                    if(row==0) Lip(c,false);
                    if(below==null || below.Y>c.Y+c.H || below.R>c.R+c.H) Lip(c,true);
                    if(row>0)
                    {
                        var back=cells[col,row-1];
                        if(back.Y+back.H<c.Y || back.R+back.H<c.R)
                            for(int k=0;k<12;k++) Line(0x152d1c,2,c.X,c.Y+k,c.X+c.W,c.R+k,105-8*k);
                    }
                }
                for(int row=0;row<rows;row++) for(int col=1;col<cols;col++)
                {
                    var c=cells[col,row]; var left=cells[col-1,row];
                    if(c.Y!=left.R) Edge(c.X,Math.Min(left.R,c.Y),c.H+Math.Abs(left.R-c.Y),c.Y<left.R?-1:1);
                }
                for(int y=0;y<h;y+=3)
                {
                    if(y>=cells[0,0].Y) Line(0x457c22,3,1,y,-rng.Next(2,10),y+2);
                    if(y>=cells[cols-1,0].R && y<h-10) Line(0x457c22,3,w-1,y,w+rng.Next(2,10),y+2);
                }
            }
            field.Save(args[2],ImageFormat.Png);
        }
    }
}
