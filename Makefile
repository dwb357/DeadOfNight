DIRS = lib src utils

install:
	for dir in $(DIRS) ; do \
		make -C $$dir install ; \
	done
