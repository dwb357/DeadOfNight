#
# Copr. 1994 David W. Berry -- All Rights Reserved
#
#  $Author: egreen $
#  $Date: 1996/07/14 02:14:58 $
#  $Revision: 1.39 $
#

C = cc
CC=g++
LD=g++
MAKEDEP=gcc
## use below for PH/UX
#SYS_CFLAGS =
#SYS_HEADER = s-hpux.h
#RANLIB = echo
## use below for A/UX
#SYS_CFLAGS =
#SYS_HEADER = s-aux.h
#RANLIB = echo
## use below for Sun Sparc
#SYS_CFLAGS = -pipe
#SYS_HEADER = s-sparc.h
#RANLIB = ranlib
## for Vax running some ultrix or other...
#SYS_CFLAGS =
#SYS_HEADER = s-ultrix.h
#RANLIB = ranlib
## for PC running some linux
SYS_CFLAGS = -m486
SYS_HEADER = s-linux.h
SYS_LDFLAGS =
RANLIB = ranlib
##
PROFILE =
OPTIMIZE = -O2
SYMBOLS = -g
LIBRARIES =
OTHER_CFLAGS = -Wall -Wno-switch -Wno-unused
CFLAGS = $(OPTIMIZE) $(SYMBOLS) $(PROFILE) $(SYS_CFLAGS) $(OTHER_CFLAGS)
CXXFLAGS = $(CFLAGS)
LDFLAGS = $(PROFILE) $(SYS_LDFLAGS)
CPP_FLAGS = $(CFLAGS)
##
LIB_DBMS = db.a
PROGS = dmserver autorun
##
##
DB_C = \
	config.$C \
	Opinion.$C \
	actor.$C \
	array.$C \
	constants.$C \
	db.mobile.$C \
	db.object.$C \
	db.player.$C \
	db.relate.$C \
	db.script.$C \
	db.utility.$C \
	db.world.$C \
	handler.$C \
	hash.$C \
	limits.$C \
	list.$C \
	memory.$C \
	multiclass.$C \
	ringlog.$C \
	sstring.$C \
	util_num.$C \
	util_str.$C

DMS_C =  \
	$(DB_C) \
	main.$C \
	Heap.$C \
	Sound.$C \
	Trap.$C \
	act.comm.$C \
	act.info.$C \
	act.move.$C \
	act.obj1.$C \
	act.obj2.$C \
	act.off.$C \
	act.other.$C \
	act.set.$C \
	act.social.$C \
	act.wizard.$C \
	block.$C \
	board.$C \
	casino.$C \
	channels.$C \
	cmdtab.$C \
	comm.$C \
	craft.$C \
	db.$C \
	editor.$C \
	engine.$C \
	enginit.$C \
	englogic.$C \
	engprecall.$C \
	events.$C \
	fight.$C \
	find.$C \
	hero.$C \
	interp.$C \
	magic.$C \
	magicutils.$C \
	mobact.$C \
	modify.$C \
	ns.$C \
	objcmd.$C \
	occur.$C \
	newsaves.$C \
	page.$C \
	parse.$C \
	periodic.$C \
	process.$C \
	recept.$C \
	relate.$C \
	sblock.$C \
	scripts.$C \
	shop.$C \
	signals.$C \
	siteban.$C \
	skill_bard.$C \
	skill_cleric.$C \
	skill_druid.$C \
	skill_paladin.$C \
	skill_psi.$C \
	skill_ranger.$C \
	skill_shifter.$C \
	skill_thief.$C \
	skill_util.$C \
	skill_warrior.$C \
	smart_mobs.$C \
	spec_ass.$C \
	spec_ast.$C \
	spec_bre.$C \
	spec_dm.$C \
	spec_gm.$C \
	spec_mobs.$C \
	spec_obj.$C \
	spec_rooms.$C \
	spec_utils.$C \
	spec_womb.$C \
	spell_par.$C \
	spells.$C \
	spelltab.$C \
	stats.$C \
	strstr.$C \
	track.$C \
	triggers.$C \
	util_time.$C \
	utility.$C \
	weather.$C \
	whod.$C \
	CGuild.cc \
	CTaggedFile.cc \
	CTaggedFactory.cc

SRCS = $(DMS_C) db.stubs.$C

HDRS =	\
	act.h \
	actor.h \
	area.h \
	array.h \
	block.h \
	board.h \
	casino.h \
	channels.h \
	cmdtab.h \
	comm.h \
	config.h \
	constants.h \
	craft.h \
	db.h \
	editor.h \
	eng_procs.h \
	engine.h \
	events.h \
	fight.h \
	find.h \
	handler.h \
	hash.h \
	heap.h \
	hero.h \
	interp.h \
	limits.h \
	list.h \
	magicutils.h \
	mobact.h \
	modify.h \
	multiclass.h \
	newsaves.h \
	ns.h \
	occur.h \
	opinion.h \
	page.h \
	parse.h \
	periodic.h \
	process.h \
	race.h \
	recept.h \
	ringlog.h \
	sblock.h \
	scripts.h \
	shop.h \
	signals.h \
	siteban.h \
	skills.h \
	smart_mobs.h \
	sound.h \
	spec.h \
	spell_proc.h \
	spell_util.h \
	spells.h \
	spelltab.h \
	sstring.h \
	stats.h \
	structs.h \
	timers.h \
	track.h \
	trap.h \
	util_mem.h \
	util_num.h \
	util_str.h \
	util_time.h \
	utility.h \
	utils.h \
	values.h \
	weather.h \
	whod.h \
	wizlist.h \
        vnum.h

SYS_HDRS = \
	s-aux.h \
	s-hpux.h \
	s-linux.h \
	s-sparc.h \
	s-ultrix.h

##
DMS_O =	$(DMS_C:.cc=.o)

DB_O =	$(DB_C:.cc=.o) db.stubs.o

OTHER_FILES = Makefile

ALL_FILES = $(HDRS) $(SYS_HDRS) $(SRCS) $(OTHER_FILES)

TAR_FILE = ../src.tar.z

all : dmserver db.a

install: $(PROGS)
	install $(PROGS) ../bin

dmserver : $(DMS_O)
	test ! -f dmserver || mv -f dmserver dms.old
	$(LD) $(LDFLAGS) -o $@ $(DMS_O) $(LIBRARIES)

dms.new : main.o $(DMS_O)
	$(LD) $(CPP_FLAGS) -o $@ $(DMS_O) $(LIBRARIES)

$(LIB_DBMS) : $(DB_O)
	rm -f $(LIB_DBMS)
	ar cq $(LIB_DBMS) $(DB_O)
	$(RANLIB) $(LIB_DBMS)

tar:
	tar cf - $(ALL_FILES) | gzip > $(TAR_FILE)

archive:
	rm -rf ../src.dist
	mkdir ../src.dist
	ln $(ALL_FILES) ../src.dist

clean : 
	rm -f dms.new dms.old dmserver $(LIB_DBMS) system.h *.o

checkouts :
	co -q $(CO_FLAGS) $(ALL_FILES)

checkins :
	ci -q $(CI_FLAGS) $(ALL_FILES)

system.h :  $(SYS_HEADER)
	rm -f system.h
	ln -s $(SYS_HEADER) system.h

.SUFFIXES: .cc,v .h,v

%.c : RCS/%.c,v
	co $@
%.cc : RCS/%.cc,v
	co $@
%.h : RCS/%.h,v
	co $@
% : RCS/%,v
	co $@

depends: $(SRCS) $(HDRS) system.h
	$(CC) -M $(CXXFLAGS) $(SRCS) > .TmpDepends
	if ! cmp -s Depends .TmpDepends ; then \
		mv .TmpDepends Depends ; \
	else \
		rm -f .TmpDepends ; \
	fi

TAGS:	$(SRCS) $(HDRS) system.h
	etags $(SRCS) $(HDRS)

TAG_O=	CTaggedFile.o CTaggedFactory.o tag.o
tag:	$(TAG_O)
	g++ -o tag $(TAG_O)
CTaggedFile.o:\
	CTaggedFile.cc CTaggedFile.h CTaggedFactory.h MTaggedObject.h
CTaggedFactory.o:\
	CTaggedFactory.cc CTaggedFactory.h MTaggedObject.h
tag.o:\
	tag.cc CTaggedFile.h CTaggedFactory.h MTaggedObject.h

-include Depends
