#
# Ｘ−Ｗｉｎｄｏｗ版 ｅｅ → ｘｅｅ
#
include ../config.mk

SHAPE_SRC = shape.cc arc.cc line.cc rect.cc oval.cc str.cc spline.cc group.cc
MISC_SRC = misc.cc geometry.cc load.cc make_panels.cc
SRCS = shapeset.cc board.cc main.cc version.cc $(SHAPE_SRC) $(MISC_SRC)
# panel.cc, load2.cc は旧版のコードでビルド対象外。

HDRS = $(addprefix $(OBJDIR)/,$(wildcard *.h))
OBJS = $(SRCS:%.cc=$(OBJDIR)/%.o)
CLASSLIB_DIR = ../classlib
CLASSLIB = $(CLASSLIB_DIR)/libPclass.a
CLASSLIB_HDRS = $(patsubst $(CLASSLIB_DIR)/%,$(CLASSLIB_DIR)/$(OBJDIR)/%,$(wildcard $(CLASSLIB_DIR)/*.h))
CPPFLAGS = -I$(OBJDIR) -I. -I$(CLASSLIB_DIR)/$(OBJDIR)

all: xee

$(OBJDIR)/%.o: $(OBJDIR)/%.cc $(HDRS) $(CLASSLIB_HDRS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

xee: $(OBJS) $(CLASSLIB)
	$(CXX) -o $@ $(OBJS) $(CLASSLIB) $(X11_LIBS) -lm

$(CLASSLIB_DIR)/$(OBJDIR)/%.h: $(CLASSLIB_DIR)/%.h
	mkdir -p $(@D)
	$(ICONV) -f UTF-8 -t EUC-JP $< > $@.tmp && mv $@.tmp $@

$(CLASSLIB):
	$(MAKE) -C $(CLASSLIB_DIR)

clean:
	rm -rf $(OBJDIR) xee

.PHONY: all clean

-include $(OBJS:%.o=%.d)
