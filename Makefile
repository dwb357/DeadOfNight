ifndef gcc3
gcc3=true
endif

DIRS = src utils lib
TARGDIR = bin log

install:
	for dir in $(TARGDIR) ; do \
		test -d $$dir || install -d $$dir ; \
	done
	for dir in $(DIRS) ; do \
		make -C $$dir install ; \
	done
