#
# Copr 1994. David W. Berry, All Rights Reserved
#

ifndef gcc3
gcc3=true
endif

SRCDIR		=
BINDIR		= ../bin/
LIBDIR		= ../lib/
INCDIR		= ../src/

BINS =	\
	ident \
	freerent \
	renum \
	equip \
	findobj \
	list \
	mapwld \
	purge \
	syntax \
	help2xml \
	board2xml
SCRS =	\
	autorun \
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

UNSUP =	\
	badpass \
	sign

PROGS =	$(SCRS) $(BINS) $(PERLS)

include ../make.config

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
	sign.c \
	help2xml.cc \
	board2xml.cc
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
LIB_DB = $(OBJDIR)misc.o $(INCDIR)$(OBJDIR)db.a

TAR_FILE = ../utils.tar.z

DIRS =	$(BINDIR) $(OBJDIR) $(LIBDIR)

all:	$(DIRS) $(addprefix $(OBJDIR),$(BINS))

install: $(DIRS) $(addprefix $(OBJDIR),$(BINS)) $(INST_BIN)

tar:
	tar cvf - $(FILES) | gzip > $(TAR_FILE)

library:
	make -C $(INCDIR) $(OBJDIR)db.a

distclean:
	rm -rf $(OBJDIR)

clean:
	rm -rf $(OBJDIR)*.o

$(OBJDIR)renum:		$(OBJDIR)renum.o $(OBJDIR)safe_ofstream.o
$(OBJDIR)findobj:	$(OBJDIR)findobj.o $(LIB_DB)
$(OBJDIR)equip:		$(OBJDIR)equip.o $(LIB_DB)
$(OBJDIR)list:		$(OBJDIR)list.o $(LIB_DB)
$(OBJDIR)purge:		$(OBJDIR)purge.o $(LIB_DB)
$(OBJDIR)syntax:	$(OBJDIR)syntax.o $(LIB_DB)
$(OBJDIR)ident:		$(OBJDIR)ident.o
$(OBJDIR)freerent:	$(OBJDIR)freerent.o
$(OBJDIR)mapwld:	$(OBJDIR)mapwld.o
$(OBJDIR)help2xml:	$(OBJDIR)help2xml.o $(LIB_DB)
$(OBJDIR)board2xml:	$(OBJDIR)board2xml.o $(LIB_DB)

include ../make.rules

TAGS:	$(HDRS) $(C_SRCS)
	etags $(HDRS) $(C_SRCS)

-include $(wildcard $(OBJDIR)*.d)
