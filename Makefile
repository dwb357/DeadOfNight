ifndef gcc3
gcc3=true
endif

DIRS = src utils lib dbedit

install:
	test -d bin || install -d bin
	make -C src install db.a
	make -C utils install
	make -C lib install
#	make -C dbedit install
	
