ifndef gcc3
gcc3=true
endif

DIRS = src utils lib dbedit

install:
	install -d bin log
	make -C src install
	make -C utils install
	make -C lib install
#	make -C dbedit install
	
