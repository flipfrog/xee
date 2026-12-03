#
#
all:
	$(MAKE) -C classlib
	$(MAKE) -C ee

clean:
	$(MAKE) -C classlib clean
	$(MAKE) -C ee clean

.PHONY: all clean
