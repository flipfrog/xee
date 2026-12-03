#
# config.mk: 共通ビルド設定（classlib/ と ee/ の Makefile から include される）
#
# ソースは UTF-8 で管理しているが、プログラム内部は EUC-JP を前提に動作する
# （上位ビットで２バイト漢字を判定し、& 0x7f で JIS に変換して XDrawString16
# で描画する）。そこでビルド時に iconv でソースを EUC-JP に変換して obj/ に
# 置き、それをコンパイルする。.epc ファイルや TeX 出力も EUC-JP になる。
#

CXX ?= c++
ICONV ?= iconv

X11_CFLAGS := $(shell pkg-config --cflags x11 xpm 2>/dev/null)
X11_LIBS   := $(shell pkg-config --libs x11 xpm 2>/dev/null || echo -lXpm -lX11)

CXXFLAGS ?= -g -O0
CXXFLAGS += -std=gnu++98 -w $(X11_CFLAGS) -MMD -MP

OBJDIR = obj
.DEFAULT_GOAL := all

# UTF-8 のソース/ヘッダを EUC-JP に変換する。
$(OBJDIR)/%.cc: %.cc | $(OBJDIR)
	$(ICONV) -f UTF-8 -t EUC-JP $< > $@.tmp && mv $@.tmp $@
$(OBJDIR)/%.h: %.h | $(OBJDIR)
	$(ICONV) -f UTF-8 -t EUC-JP $< > $@.tmp && mv $@.tmp $@

$(OBJDIR):
	mkdir -p $@

.PRECIOUS: $(OBJDIR)/%.cc $(OBJDIR)/%.h
