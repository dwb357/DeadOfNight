DIRS = src utils lib dbedit

install:
	install -d bin
	make -C src install db.a
	make -C utils install
	make -C lib install
#	make -C dbedit install
	
