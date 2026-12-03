//
// vcanvas.cc: 仮想 PseudoColor キャンバス（vcanvas.h 参照）。
//
#define VCANVAS_IMPL
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <vcanvas.h>

// 描画範囲が分からないもの（線幅や文字の大きさ）に付ける余白。
#define PAD 16
// イベントが溜まっていても、この数だけ処理したら一度転送する。
#define FLUSH_INTERVAL 16

static struct {
  Display* dpy;
  Window win;          // 本物のキャンバスウィンドウ。
  Window parent;       // スクロール用の親ウィンドウ（表示範囲）。
  Pixmap pm;           // インデックス値を格納する仮想フレームバッファ。
  int pm_w, pm_h;
  int depth;
  unsigned long bg;    // 背景のインデックス値。
  unsigned long lut[256];
  GC fill_gc;          // Pixmap の塗り潰し用。
  GC copy_gc;          // ウィンドウへの転送用。
  int dirty;
  int dx0, dy0, dx1, dy1; // 変更範囲（キャンバス座標、dx1/dy1 は含まない）。
  int since_flush;
} vc;

static inline int target( Drawable d )
{
  return vc.pm != None && d == vc.win;
}

static void damage( int x0, int y0, int x1, int y1 )
{
  if( x0 > x1 ){ int t = x0; x0 = x1; x1 = t; }
  if( y0 > y1 ){ int t = y0; y0 = y1; y1 = t; }
  x0 -= PAD, y0 -= PAD, x1 += PAD+1, y1 += PAD+1;
  if( !vc.dirty ){
    vc.dx0 = x0, vc.dy0 = y0, vc.dx1 = x1, vc.dy1 = y1;
    vc.dirty = 1;
  }else{
    if( x0 < vc.dx0 ) vc.dx0 = x0;
    if( y0 < vc.dy0 ) vc.dy0 = y0;
    if( x1 > vc.dx1 ) vc.dx1 = x1;
    if( y1 > vc.dy1 ) vc.dy1 = y1;
  }
}

static void damage_all()
{
  vc.dx0 = vc.dy0 = 0;
  vc.dx1 = vc.pm_w, vc.dy1 = vc.pm_h;
  vc.dirty = 1;
}

static void damage_points( XPoint* p, int n, int mode )
{
  if( n <= 0 ) return;
  if( mode == CoordModePrevious ){ damage_all(); return; }
  int x0 = p[0].x, y0 = p[0].y, x1 = p[0].x, y1 = p[0].y;
  for( int i = 1 ; i < n ; i++ ){
    if( p[i].x < x0 ) x0 = p[i].x;
    if( p[i].x > x1 ) x1 = p[i].x;
    if( p[i].y < y0 ) y0 = p[i].y;
    if( p[i].y > y1 ) y1 = p[i].y;
  }
  damage( x0, y0, x1, y1 );
}

// 文字列の範囲は GC のフォントが分からないので、大きめに見積もる。
static void damage_text( int x, int y, int nchars, int cw )
{
  damage( x, y-64, x+nchars*cw, y+32 );
}

//
// Pixmap をウィンドウの大きさに合わせる（キャンバスサイズの変更に追従）。
//
static void fit_pixmap( int w, int h )
{
  if( vc.pm != None && w == vc.pm_w && h == vc.pm_h )
    return;
  Pixmap npm = XCreatePixmap( vc.dpy, vc.win, w, h, vc.depth );
  if( vc.fill_gc == NULL )
    vc.fill_gc = XCreateGC( vc.dpy, npm, 0, NULL );
  XSetFunction( vc.dpy, vc.fill_gc, GXcopy );
  XSetForeground( vc.dpy, vc.fill_gc, vc.bg );
  XFillRectangle( vc.dpy, npm, vc.fill_gc, 0, 0, w, h );
  if( vc.pm != None ){
    XCopyArea( vc.dpy, vc.pm, npm, vc.fill_gc, 0, 0,
	      vc.pm_w < w ? vc.pm_w : w, vc.pm_h < h ? vc.pm_h : h, 0, 0 );
    XFreePixmap( vc.dpy, vc.pm );
  }
  vc.pm = npm, vc.pm_w = w, vc.pm_h = h;
  damage_all();
}

//
// vcanvas_attach():
//
void vcanvas_attach( Display* dpy, Window win, unsigned long bg )
{
  Window root, parent, *children;
  unsigned int n;
  XWindowAttributes attr;

  vc.dpy = dpy;
  vc.win = win;
  vc.bg = bg;
  XGetWindowAttributes( dpy, win, &attr );
  vc.depth = attr.depth;
  if( XQueryTree( dpy, win, &root, &parent, &children, &n ) ){
    if( children != NULL ) XFree( children );
    vc.parent = parent;
  }else{
    vc.parent = None;
  }
  for( int i = 0 ; i < 256 ; i++ )
    vc.lut[i] = BlackPixel( dpy, DefaultScreen(dpy) );
  vc.copy_gc = XCreateGC( dpy, win, 0, NULL );
  fit_pixmap( attr.width, attr.height );
}

void vcanvas_set_lut( const unsigned long lut[256] )
{
  memcpy( vc.lut, lut, sizeof(vc.lut) );
  if( vc.pm != None )
    damage_all();
}

int vcanvas_active()
{
  return vc.pm != None;
}

//
// vcanvas_flush(): 変更範囲のうち表示されている部分を、LUT で色に変換して
//                  ウィンドウへ転送する。
//
void vcanvas_flush()
{
  if( vc.pm == None || !vc.dirty )
    return;
  vc.dirty = 0;
  vc.since_flush = 0;

  Window root;
  int wx, wy;
  unsigned int ww, wh, bw, depth;
  if( !XGetGeometry( vc.dpy, vc.win, &root, &wx, &wy, &ww, &wh, &bw, &depth ) )
    return;
  if( (int)ww != vc.pm_w || (int)wh != vc.pm_h ){
    fit_pixmap( ww, wh );
    vc.dirty = 0;
  }

  // XGetGeometry() の位置は枠線の外側なので、内側の原点に直す。
  wx += bw, wy += bw;
  // 表示範囲（親ウィンドウ内に見えている部分）をキャンバス座標で求める。
  int x0 = 0, y0 = 0, x1 = vc.pm_w, y1 = vc.pm_h;
  if( vc.parent != None ){
    int px, py;
    unsigned int pw, ph, pbw;
    if( XGetGeometry( vc.dpy, vc.parent, &root, &px, &py, &pw, &ph,
		     &pbw, &depth ) ){
      if( -wx > x0 ) x0 = -wx;
      if( -wy > y0 ) y0 = -wy;
      if( (int)pw - wx < x1 ) x1 = pw - wx;
      if( (int)ph - wy < y1 ) y1 = ph - wy;
    }
  }
  if( vc.dx0 > x0 ) x0 = vc.dx0;
  if( vc.dy0 > y0 ) y0 = vc.dy0;
  if( vc.dx1 < x1 ) x1 = vc.dx1;
  if( vc.dy1 < y1 ) y1 = vc.dy1;
  if( x0 >= x1 || y0 >= y1 )
    return;

  int w = x1 - x0, h = y1 - y0;
  XImage* img = XGetImage( vc.dpy, vc.pm, x0, y0, w, h, AllPlanes, ZPixmap );
  if( img == NULL )
    return;
  static const unsigned int one = 1;
  int host_lsb = *(const unsigned char*)&one == 1;
  if( img->bits_per_pixel == 32 &&
     (img->byte_order == LSBFirst) == host_lsb ){
    for( int y = 0 ; y < h ; y++ ){
      unsigned int* p = (unsigned int*)(img->data + y*img->bytes_per_line);
      for( int x = 0 ; x < w ; x++ )
	p[x] = (unsigned int)vc.lut[ p[x] & 0xff ];
    }
  }else{
    for( int y = 0 ; y < h ; y++ )
      for( int x = 0 ; x < w ; x++ )
	XPutPixel( img, x, y, vc.lut[ XGetPixel( img, x, y ) & 0xff ] );
  }
  XPutImage( vc.dpy, vc.win, vc.copy_gc, img, 0, 0, x0, y0, w, h );
  XDestroyImage( img );
}

//
// vc_XNextEvent(): イベントを待つ前に、溜まっている変更を転送する。
//
int vc_XNextEvent( Display* dpy, XEvent* event )
{
  if( vc.pm != None && vc.dirty &&
     (XPending( dpy ) == 0 || ++vc.since_flush >= FLUSH_INTERVAL) )
    vcanvas_flush();
  int r = XNextEvent( dpy, event );
  if( vc.pm != None && event->type == Expose && event->xexpose.window == vc.win ){
    // サーバが実背景色で消した部分を、仮想フレームバッファから描き直す。
    damage( event->xexpose.x, event->xexpose.y,
	   event->xexpose.x + event->xexpose.width,
	   event->xexpose.y + event->xexpose.height );
  }
  return r;
}

//
// 以下、キャンバスウィンドウ宛ての描画を Pixmap に振り向けるラッパー。
//
int vc_XDrawLine( Display* dpy, Drawable d, GC gc,
		 int x1, int y1, int x2, int y2 )
{
  if( !target(d) ) return XDrawLine( dpy, d, gc, x1, y1, x2, y2 );
  damage( x1, y1, x2, y2 );
  return XDrawLine( dpy, vc.pm, gc, x1, y1, x2, y2 );
}

int vc_XDrawLines( Display* dpy, Drawable d, GC gc,
		  XPoint* p, int n, int mode )
{
  if( !target(d) ) return XDrawLines( dpy, d, gc, p, n, mode );
  damage_points( p, n, mode );
  return XDrawLines( dpy, vc.pm, gc, p, n, mode );
}

int vc_XDrawRectangle( Display* dpy, Drawable d, GC gc, int x, int y,
		      unsigned int w, unsigned int h )
{
  if( !target(d) ) return XDrawRectangle( dpy, d, gc, x, y, w, h );
  damage( x, y, x+(int)w, y+(int)h );
  return XDrawRectangle( dpy, vc.pm, gc, x, y, w, h );
}

int vc_XFillRectangle( Display* dpy, Drawable d, GC gc, int x, int y,
		      unsigned int w, unsigned int h )
{
  if( !target(d) ) return XFillRectangle( dpy, d, gc, x, y, w, h );
  damage( x, y, x+(int)w, y+(int)h );
  return XFillRectangle( dpy, vc.pm, gc, x, y, w, h );
}

int vc_XDrawArc( Display* dpy, Drawable d, GC gc, int x, int y,
		unsigned int w, unsigned int h, int a1, int a2 )
{
  if( !target(d) ) return XDrawArc( dpy, d, gc, x, y, w, h, a1, a2 );
  damage( x, y, x+(int)w, y+(int)h );
  return XDrawArc( dpy, vc.pm, gc, x, y, w, h, a1, a2 );
}

int vc_XFillArc( Display* dpy, Drawable d, GC gc, int x, int y,
		unsigned int w, unsigned int h, int a1, int a2 )
{
  if( !target(d) ) return XFillArc( dpy, d, gc, x, y, w, h, a1, a2 );
  damage( x, y, x+(int)w, y+(int)h );
  return XFillArc( dpy, vc.pm, gc, x, y, w, h, a1, a2 );
}

int vc_XFillPolygon( Display* dpy, Drawable d, GC gc,
		    XPoint* p, int n, int shape, int mode )
{
  if( !target(d) ) return XFillPolygon( dpy, d, gc, p, n, shape, mode );
  damage_points( p, n, mode );
  return XFillPolygon( dpy, vc.pm, gc, p, n, shape, mode );
}

int vc_XDrawString( Display* dpy, Drawable d, GC gc, int x, int y,
		   const char* s, int n )
{
  if( !target(d) ) return XDrawString( dpy, d, gc, x, y, s, n );
  damage_text( x, y, n, 32 );
  return XDrawString( dpy, vc.pm, gc, x, y, s, n );
}

int vc_XDrawString16( Display* dpy, Drawable d, GC gc, int x, int y,
		     const XChar2b* s, int n )
{
  if( !target(d) ) return XDrawString16( dpy, d, gc, x, y, s, n );
  damage_text( x, y, n, 64 );
  return XDrawString16( dpy, vc.pm, gc, x, y, s, n );
}

int vc_XDrawImageString( Display* dpy, Drawable d, GC gc, int x, int y,
			const char* s, int n )
{
  if( !target(d) ) return XDrawImageString( dpy, d, gc, x, y, s, n );
  damage_text( x, y, n, 32 );
  return XDrawImageString( dpy, vc.pm, gc, x, y, s, n );
}

int vc_XDrawImageString16( Display* dpy, Drawable d, GC gc, int x, int y,
			  const XChar2b* s, int n )
{
  if( !target(d) ) return XDrawImageString16( dpy, d, gc, x, y, s, n );
  damage_text( x, y, n, 64 );
  return XDrawImageString16( dpy, vc.pm, gc, x, y, s, n );
}

//
// vc_XClearArea(): 仮想フレームバッファを背景インデックスで塗り潰してから、
//                  本物のウィンドウも消す（exposures が真なら Expose が来る）。
//
int vc_XClearArea( Display* dpy, Window w, int x, int y,
		  unsigned int width, unsigned int height, Bool exposures )
{
  if( target(w) ){
    int cw = width  ? (int)width  : vc.pm_w - x;
    int ch = height ? (int)height : vc.pm_h - y;
    XSetForeground( dpy, vc.fill_gc, vc.bg );
    XFillRectangle( dpy, vc.pm, vc.fill_gc, x, y, cw, ch );
    damage( x, y, x+cw, y+ch );
  }
  return XClearArea( dpy, w, x, y, width, height, exposures );
}

int vc_XClearWindow( Display* dpy, Window w )
{
  if( target(w) ){
    XSetForeground( dpy, vc.fill_gc, vc.bg );
    XFillRectangle( dpy, vc.pm, vc.fill_gc, 0, 0, vc.pm_w, vc.pm_h );
    damage_all();
  }
  return XClearWindow( dpy, w );
}
