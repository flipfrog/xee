#
# classlib: ウィジェットクラスライブラリ
#
include ../config.mk

SRCS = widget.cc button.cc xfontpair.cc check.cc tile.cc \
	message.cc icon.cc scrollbar.cc  menubar.cc text.cc \
	panel.cc frame.cc skkserv.cc skkfep.cc canvas.cc xcontext.cc \
	vcanvas.cc

HDRS = $(addprefix $(OBJDIR)/,$(wildcard *.h))
OBJS = $(SRCS:%.cc=$(OBJDIR)/%.o)
CLASSLIB = libPclass.a
# 変換済みディレクトリを先に、ビットマップ等のために元ディレクトリも探す。
CPPFLAGS = -I$(OBJDIR) -I.

all: $(CLASSLIB) xtest

headers: $(HDRS)

$(OBJDIR)/%.o: $(OBJDIR)/%.cc $(HDRS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(CLASSLIB): $(OBJS)
	rm -f $@
	ar rc $@ $(OBJS)
	ranlib $@

xtest: $(OBJDIR)/test.o $(CLASSLIB)
	$(CXX) -o $@ $(OBJDIR)/test.o $(CLASSLIB) $(X11_LIBS)

clean:
	rm -rf $(OBJDIR) $(CLASSLIB) xtest

.PHONY: all headers clean

-include $(OBJS:%.o=%.d) $(OBJDIR)/test.d
