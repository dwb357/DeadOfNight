
FILES.null =	ban.list
SUBS =		books rooms
FILES.dtd =	$(addsuffix /DeadOfNight.dtd, $(SUBS))

install:	$(SUBS) $(FILES.null) $(FILES.dtd) players.d help_table.xml

distclean:	clean

clean:

include ../make.config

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
