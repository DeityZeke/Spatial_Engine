if(-not ('SpatialMenuProbe' -as [type])) {
    Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Text;
using System.Drawing;
using System.Runtime.InteropServices;
public static class SpatialMenuProbe {
    delegate bool Callback(IntPtr window, IntPtr data);
    [DllImport("user32.dll")] static extern bool EnumWindows(Callback callback, IntPtr data);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w, out uint id);
    [DllImport("user32.dll")] static extern int GetClassName(IntPtr w, StringBuilder name, int n);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w);
    [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr w);
    [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr w, out Rectangle rect);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr w, int m, IntPtr key, IntPtr lp);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr w,IntPtr dc,int flags);
    public static IntPtr Find(int process, string type) {
        IntPtr found = IntPtr.Zero;
        EnumWindows((w, data) => {
            uint id;
            GetWindowThreadProcessId(w,out id);
            if(id!=process || !IsWindowVisible(w) || !IsWindowEnabled(w))return true;
            var name=new StringBuilder(128);
            GetClassName(w,name,128);
            if(name.ToString()!=type)return true;
            found=w;
            return false;
        },IntPtr.Zero);
        return found;
    }
    public static void Key(IntPtr w,int key) {
        Hold(w,key,0);
    }
    public static void Hold(IntPtr w,int key,int ms) {
        if(!PostMessage(w,256,(IntPtr)key,IntPtr.Zero))throw new Exception("Could not press key");
        if(ms>0)System.Threading.Thread.Sleep(ms);
        if(!PostMessage(w,257,(IntPtr)key,IntPtr.Zero))throw new Exception("Could not release key");
    }
    public static void Click(IntPtr w,int x,int y) {
        Rectangle r;
        GetClientRect(w,out r);
        int width=Math.Min(r.Width,r.Height*16/9),height=width*9/16;
        int u=(r.Width-width)/2+width*x/1280,v=(r.Height-height)/2+height*y/720;
        var point=(IntPtr)(u+(v<<16));
        if(!PostMessage(w,513,(IntPtr)1,point) || !PostMessage(w,514,IntPtr.Zero,point))
            throw new Exception("Could not click menu");
    }
    public static void Capture(IntPtr w,string file) {
        Rectangle r;
        GetClientRect(w,out r);
        using(var image=new Bitmap(r.Width,r.Height)) {
            using(var graphics=Graphics.FromImage(image)) {
                var dc=graphics.GetHdc();
                var result=PrintWindow(w,dc,1);
                graphics.ReleaseHdc(dc);
                if(!result)throw new Exception("Menu capture failed");
            }
            if(image.GetPixel(r.Width/4,r.Height/8)==image.GetPixel(r.Width*3/4,r.Height/8))
                throw new Exception("No visible menu content");
            image.Save(file,System.Drawing.Imaging.ImageFormat.Png);
        }
    }
}
'@
}
