#
# Copr 1994. David W. Berry, All Rights Reserved
#
SRCDIR = ../src
CFLAGS = -g
CXXFLAGS = -I$(SRCDIR) -g

BINS =	list \
	purge \
	syntax \
	freerent \
	findobj \
	equip \
	ident \
	renum \
	sign
SCRS =	backup_lib \
	backup_wld \
	checksort \
	dg-to-don.wld \
	findpurged \
	unpurge \
	makeare \
	maketiny \
	split \
	splitare
UTILS =	$(BINS) $(SCRS)
C_SRCS =list.cc \
	purge.cc \
	syntax.cc \
	freerent.cc \
	findobj.cc \
	equip.cc \
	misc.cc \
	ident.cc \
	renum.cc \
	sign.c
SRCS =	$(C_SRCS) \
	backup_lib.sh \
	backup_wld.sh \
	checksort.sh \
	dg-to-don.wld.pl \
	findpurged.sh \
	unpurge.sh \
	makeare.pl \
	maketiny.pl \
	split.pl \
	splitare.pl
HDRS =	libdb.h
FILES =	$(SRCS) $(HDRS) Makefile
LIB_DB = misc.o $(SRCDIR)/db.a

TAR_FILE = ../utils.tar.z

.SUFFIXES:	.sh .pl
.sh:
	cp $*.sh $*
	chmod a+x $*

.pl:
	cp $*.pl $*
	chmod a+x $*

all:	$(UTILS)

install:	install_bin install_scr

install_bin: $(BINS)
	for file in $? ; do \
		if [ $$file -nt ../bin/$$file -o \! -x ../bin/$$file ]; then \
			echo $$file ; \
			install -s $$file ../bin ; \
		fi ; \
	done

install_scr: $(SCRS)
	for file in $? ; do \
		if [ $$file -nt ../bin/$$file -o \! -x ../bin/$$file ]; then \
			echo $$file ; \
			install $$file ../bin ; \
		fi ; \
	done

tar:
	tar cvf - $(FILES) | gzip > $(TAR_FILE)

clean:
	rm -rf $(UTILS) *.o

protect:
	chmod a-w $(FILES)

list : list.o $(LIB_DB)
	$(CXX) $(CFLAGS) list.o $(LIB_DB) -o list
purge: purge.o $(LIB_DB)
	$(CXX) $(CFLAGS) purge.o $(LIB_DB) -o purge
syntax: syntax.o $(LIB_DB)
	$(CXX) $(CFLAGS) syntax.o $(LIB_DB) -o syntax
freerent: freerent.o
	$(CXX) $(CFLAGS) freerent.o -o freerent
flserver: flserver.o $(LIB_DB)
	$(CXX) $(CFLAGS) flserver.o $(LIB_DB) -o flserver
findobj: findobj.o $(LIB_DB)
	$(CXX) $(CFLAGS) findobj.o $(LIB_DB) -o findobj
equip: equip.o $(LIB_DB)
	$(CXX) $(CFLAGS) equip.o $(LIB_DB) -o equip
ident:	ident.o
	$(CXX) $(CFLAGS) ident.o -o ident
renum:	renum.o safe_ofstream.o
	$(CXX) $(CFLAGS) renum.o safe_ofstream.o -o renum

depends:$(HDRS) $(C_SRCS)
	gcc -M $(CXXFLAGS) $(C_SRCS) > Depends

TAGS:	$(HDRS) $(C_SRCS)
	etags $(HDRS) $(C_SRCS)

-include Depends
