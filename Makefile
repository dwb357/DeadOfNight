DIRS = src utils lib dbedit

install:
	install -d bin
	for dir in $(DIRS) ; do \
		make -C $$dir install ; \
	done
