
FILE.lst =	tinyworld.lst
ZONES = 	$(shell sed -e 's/ .*//g' $(FILE.lst) | sed -e '/^\#/d')
FILES.are =	$(addsuffix .are, $(ZONES))

tinyworld.zon: $(FILE.lst) $(FILES.are)
	maketiny $(FILE.lst)

vpath %.are zones

