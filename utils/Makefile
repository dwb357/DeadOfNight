#
# Copr 1994. David W. Berry, All Rights Reserved
#
SRCDIR = ../src
CFLAGS = -g
CXXFLAGS = -I$(SRCDIR) -g
BINSTALL_FLAGS = -m 0775

BINS =	\
	badpass \
	ident \
	freerent \
	sign \
	renum \
	equip \
	findobj \
	list \
	mapwld \
	purge \
	syntax
SCRS =	\
	backup_lib \
	backup_wld \
	checksort \
	findpurged \
	unpurge
PERLS =	\
	demerc \
	dg-to-don.mob \
	dg-to-don.obj \
	dg-to-don.wld \
	dg-to-don.zon \
	heros \
	makeare \
	maketiny \
	split \
	splitare

UTILS =	$(SCRS) $(PERLS) $(BINS)
BINDIR = ../bin/
INST_BIN = $(addprefix $(BINDIR), $(UTILS))
C_SRCS =badpass.cc \
	list.cc \
	purge.cc \
	syntax.cc \
	freerent.cc \
	findobj.cc \
	equip.cc \
	mapwld.c \
	misc.cc \
	ident.cc \
	renum.cc \
	sign.c
SRCS =	$(C_SRCS) \
	backup_lib.sh \
	backup_wld.sh \
	checksort.sh \
	demerc.pl \
	dg-to-don.mob.pl \
	dg-to-don.obj.pl \
	dg-to-don.wld.pl \
	dg-to-don.zon.pl \
	findpurged.sh \
	heros.pl \
	unpurge.sh \
	makeare.pl \
	maketiny.pl \
	split.pl \
	splitare.pl
HDRS =	libdb.h
FILES =	$(SRCS) $(HDRS) Makefile
LIB_DB = misc.o $(SRCDIR)/obj/db.a

TAR_FILE = ../utils.tar.z

all:	$(BINS)

install: $(INST_BIN)

$(BINDIR)% : %.sh
	install $(BINSTALL_FLAGS) $< $@

$(BINDIR)% : %.pl
	install $(BINSTALL_FLAGS) $< $@

$(BINDIR)% : %
	install $(BINSTALL_FLAGS) -s $< $@

tar:
	tar cvf - $(FILES) | gzip > $(TAR_FILE)

clean:
	rm -rf $(UTILS) *.o *.d

protect:
	chmod a-w $(FILES)

badpass : badpass.o $(LIB_DB)
	$(CXX) $(CFLAGS) badpass.o $(LIB_DB) -lgdbm -o badpass
list : list.o $(LIB_DB)
	$(CXX) $(CFLAGS) list.o $(LIB_DB) -o list
purge: purge.o $(LIB_DB)
	$(CXX) $(CFLAGS) purge.o $(LIB_DB) -o purge
syntax: syntax.o $(LIB_DB)
	$(CXX) $(CFLAGS) syntax.o $(LIB_DB) -o syntax
flserver: flserver.o $(LIB_DB)
	$(CXX) $(CFLAGS) flserver.o $(LIB_DB) -o flserver
findobj: findobj.o $(LIB_DB)
	$(CXX) $(CFLAGS) findobj.o $(LIB_DB) -o findobj
equip: equip.o $(LIB_DB)
	$(CXX) $(CFLAGS) equip.o $(LIB_DB) -o equip
renum:	renum.o safe_ofstream.o
	$(CXX) $(CFLAGS) renum.o safe_ofstream.o -o renum

%.o:	%.cc
	$(CXX) -c -o $@ $(CXXFLAGS) $<
	@$(CXX) -MM $(CXXFLAGS) $< > $*.d

%.o:	%.c
	$(CC) -c -o $@ $(CFLAGS) $<
	@$(CC) -MM $(CFLAGS) $< > $*.d

%:	%.c
	$(CC) -o $@ $(CFLAGS) $<
	@$(CC) -MM $(CFLAGS) $< > $*.d

%:	%.cc
	$(CXX) -o $@ $(CXXFLAGS) $<
	@$(CXX) -MM $(CXXFLAGS) $< > $*.d

TAGS:	$(HDRS) $(C_SRCS)
	etags $(HDRS) $(C_SRCS)

-include $(wildcard *.d)
