//
// vcanvas.h: 仮想 PseudoColor キャンバス。
//
// xee の描画は 8bit PseudoColor を前提に、XAllocColorCells() で確保した
// ビットプレーン（図形・ラバーバンド・カーソル）を、プレーンマスクと
// GXset/GXclear で個別に書き換える方式で作られている。24bit TrueColor の
// ディスプレイでは、このカラーセルが確保できない。
//
// そこで TrueColor のときは、キャンバスウィンドウと同じ深さの Pixmap を
// 「インデックス値を格納する仮想フレームバッファ」として用意し、キャンバス
// ウィンドウ宛ての描画をすべてその Pixmap に振り向ける。プレーンマスクや
// 論理演算はサーバ側でピクセル値のビット演算として行われるので、元の描画
// コードはそのまま動く。変更のあった範囲は、XNextEvent() でイベントを待つ
// 前に、インデックス→実際の色の変換表(LUT)を通して本物のウィンドウへ転送
// する。
//
// このヘッダは local_types.h から読み込まれ、以下の Xlib 関数を同じ引数の
// vc_ 版に置き換える。vc_ 版は、対象がキャンバスウィンドウでなければ元の
// 関数をそのまま呼ぶ。
//
#ifndef __vcanvas_h
#define __vcanvas_h

#include <X11/Xlib.h>

// キャンバスウィンドウ win を仮想キャンバスにする。bg は背景のインデックス値。
void vcanvas_attach( Display* dpy, Window win, unsigned long bg );
// インデックス値（下位８ビット）→実際のピクセル値の変換表を設定する。
void vcanvas_set_lut( const unsigned long lut[256] );
// 仮想キャンバスが有効かどうか。
int vcanvas_active();
// 変更のあった範囲をウィンドウへ転送する。
void vcanvas_flush();

int vc_XNextEvent( Display*, XEvent* );
int vc_XDrawLine( Display*, Drawable, GC, int, int, int, int );
int vc_XDrawLines( Display*, Drawable, GC, XPoint*, int, int );
int vc_XDrawRectangle( Display*, Drawable, GC, int, int,
		      unsigned int, unsigned int );
int vc_XFillRectangle( Display*, Drawable, GC, int, int,
		      unsigned int, unsigned int );
int vc_XDrawArc( Display*, Drawable, GC, int, int,
		unsigned int, unsigned int, int, int );
int vc_XFillArc( Display*, Drawable, GC, int, int,
		unsigned int, unsigned int, int, int );
int vc_XFillPolygon( Display*, Drawable, GC, XPoint*, int, int, int );
int vc_XDrawString( Display*, Drawable, GC, int, int, const char*, int );
int vc_XDrawString16( Display*, Drawable, GC, int, int, const XChar2b*, int );
int vc_XDrawImageString( Display*, Drawable, GC, int, int, const char*, int );
int vc_XDrawImageString16( Display*, Drawable, GC, int, int,
			  const XChar2b*, int );
int vc_XClearArea( Display*, Window, int, int,
		  unsigned int, unsigned int, Bool );
int vc_XClearWindow( Display*, Window );

#ifndef VCANVAS_IMPL
#define XNextEvent            vc_XNextEvent
#define XDrawLine             vc_XDrawLine
#define XDrawLines            vc_XDrawLines
#define XDrawRectangle        vc_XDrawRectangle
#define XFillRectangle        vc_XFillRectangle
#define XDrawArc              vc_XDrawArc
#define XFillArc              vc_XFillArc
#define XFillPolygon          vc_XFillPolygon
#define XDrawString           vc_XDrawString
#define XDrawString16         vc_XDrawString16
#define XDrawImageString      vc_XDrawImageString
#define XDrawImageString16    vc_XDrawImageString16
#define XClearArea            vc_XClearArea
#define XClearWindow          vc_XClearWindow
#endif // VCANVAS_IMPL

#endif // __vcanvas_h
