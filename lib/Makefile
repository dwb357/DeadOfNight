
FILE.lst =	tinyworld.lst
ZONES = 	$(shell sed -e 's/[ 	].*//g' $(FILE.lst) | sed -e '/^\#/d')
FILES.are =	$(addsuffix .are, $(ZONES))
FILES.null =	ban.list
SUBS =		books rooms
FILES.dtd =	$(addsuffix /DeadOfNight.dtd, $(SUBS))

install:	$(SUBS) tinyworld.zon $(FILES.null) $(FILES.dtd) players.d help_table.xml

distclean:	clean

clean:
	rm -rf tinyworld.zon
	rm -rf tinyworld.mob
	rm -rf tinyworld.obj
	rm -rf tinyworld.wld
	rm -rf tinyworld.shp

include ../make.config

tinyworld.zon: $(FILE.lst) $(FILES.are)
	$(PERL) ../bin/maketiny $(FILE.lst)

$(FILES.null):
	cp /dev/null $@

$(SUBS):
	install -m2770 -d $@

$(FILES.dtd):
	ln -sf ../DeadOfNight.dtd $@

players.d:	DeadOfNight.dtd
	install -m2770 -d players.d
	for i in a b c d e f g h i j k l m n o p q r s t u v w x y z ; do \
		install -m2770 -d players.d/$$i ; \
		ln -sf ../../DeadOfNight.dtd players.d/$$i ; \
	done

help_table.xml:	help_table
	../bin/help2xml

vpath %.are zones

