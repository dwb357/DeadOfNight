#
# Copr. 1994 David W. Berry -- All Rights Reserved
#
#  $Author: dwb $
#  $Date: 1998/07/06 23:56:10 $
#  $Revision: 1.60 $
#

#
# Basic Options
#
PROFILE		:=
OPTIMIZE	:= -O2
SYMBOLS		:= -g
OTHER_CFLAGS	:= -Wall -Wno-switch -Wno-unused
CFLAGS		:= $(OPTIMIZE) $(SYMBOLS) $(PROFILE) $(OTHER_CFLAGS)
CXXFLAGS	:= $(CFLAGS)
CPPFLAGS	:= 
LDFLAGS		:= $(SYMBOLS) $(PROFILE)


## for PC running RedHat Linux 5.0 (with glibc2)
OTHER_CFLAGS	+= -m486 
SYS_HEADER	= s-linux.h
SYS_LDFLAGS	=
LIBRARIES	= -lcrypt
BINSTALL_FLAGS	= -m 0775


#
# target names
#
LIB_DBMS	= db.a
BINS		= dmserver
SCRS		= autorun
PROGS		= $(BINS) $(SCRS)
BINDIR		= ../bin/
INST_BIN = $(addprefix $(BINDIR), $(PROGS))

#
# source files
#
## files that go into portable(?) db.a
DB_C = \
	config.cc \
	Opinion.cc \
	actor.cc \
	array.cc \
	constants.cc \
	db.mobile.cc \
	db.object.cc \
	db.player.cc \
	db.relate.cc \
	db.script.cc \
	db.utility.cc \
	db.world.cc \
	handler.cc \
	hash.cc \
	limits.cc \
	list.cc \
	memory.cc \
	multiclass.cc \
	ringlog.cc \
	sstring.cc \
	util_num.cc \
	util_str.cc \
	CAliases.cc \
	CTaggedFile.cc \
	CTaggedFactory.cc \
	MTaggedObject.cc

## all the source files we use
FILES_c =  \
	$(DB_C) \
	main.cc \
	Heap.cc \
	Sound.cc \
	Trap.cc \
	act.comm.cc \
	act.info.cc \
	act.move.cc \
	act.obj1.cc \
	act.obj2.cc \
	act.off.cc \
	act.other.cc \
	act.set.cc \
	act.social.cc \
	act.wizard.cc \
	block.cc \
	board.cc \
	casino.cc \
	channels.cc \
	cmdtab.cc \
	comm.cc \
	craft.cc \
	db.cc \
	editor.cc \
	engine.cc \
	enginit.cc \
	englogic.cc \
	engprecall.cc \
	events.cc \
	fight.cc \
	find.cc \
	hero.cc \
	interp.cc \
	magic.cc \
	magicutils.cc \
	mobact.cc \
	modify.cc \
	ns.cc \
	objcmd.cc \
	occur.cc \
	newsaves.cc \
	page.cc \
	parse.cc \
	periodic.cc \
	process.cc \
	recept.cc \
	relate.cc \
	sblock.cc \
	scripts.cc \
	shop.cc \
	signals.cc \
	siteban.cc \
	skill_bard.cc \
	skill_cleric.cc \
	skill_druid.cc \
	skill_paladin.cc \
	skill_psi.cc \
	skill_ranger.cc \
	skill_shifter.cc \
	skill_thief.cc \
	skill_util.cc \
	skill_warrior.cc \
	smart_mobs.cc \
	spec.cc \
	spec_ass.cc \
	spec_ast.cc \
	spec_bre.cc \
	spec_dm.cc \
	spec_gm.cc \
	spec_mobs.cc \
	spec_obj.cc \
	spec_rooms.cc \
	spec_utils.cc \
	spec_womb.cc \
	spell_glue.cc \
	spell_par.cc \
	spells.cc \
	spelltab.cc \
	stats.cc \
	strstr.cc \
	textfiles.cc \
	track.cc \
	triggers.cc \
	util_time.cc \
	utility.cc \
	weather.cc \
	whod.cc \
	CGuild.cc \

## headers
FILES_h = \
	act.h \
	actor.h \
	area.h \
	array.h \
	board.h \
	casino.h \
	channels.h \
	cmdtab.h \
	comm.h \
	config.h \
	constants.h \
	craft.h \
	db.h \
	db.events.h \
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
	regen.h \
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
	textfiles.h \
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
        vnum.h \
	CAliases.h \
	CGuild.h \

SYS_HDRS = \
	s-aux.h \
	s-hpux.h \
	s-linux.h \
	s-sparc.h \
	s-ultrix.h

##
DB_O =	$(DB_C:.cc=.o) db.stubs.o

FILES_d = $(addprefix ., $(FILES_c:.cc=.d) db.stubs.d)
FILES_o = $(FILES_c:.cc=.o)

all : dmserver db.a

install: $(INST_BIN) db.a

$(BINDIR)% : %.sh
	install $(BINSTALL_FLAGS) $< $@

$(BINDIR)% : %
	strip $< -o $@
	chmod 775 $@

dmserver : $(FILES_o)
	$(CXX) $(LDFLAGS) -o $@ $(FILES_o) $(LIBRARIES)

$(LIB_DBMS) : $(DB_O)
	rm -f $(LIB_DBMS)
	ar cq $(LIB_DBMS) $(DB_O)

clean : 
	rm -f dmserver $(LIB_DBMS) system.h *.o .*.d

system.h :  $(SYS_HEADER)
	rm -f system.h
	ln -s $(SYS_HEADER) system.h

spell_glue.cc: MakeSpellGlue spell_list
	/bin/sed -e '/^\/\* MACHINE GENERATED STARTS HERE \*\//,$$d' \
		spell_glue.cc > spell_glue.tmp
	echo '/* MACHINE GENERATED STARTS HERE */' >> spell_glue.tmp
	echo '' >> spell_glue.tmp
	./MakeSpellGlue spell_list >> spell_glue.tmp
	mv spell_glue.cc spell_glue.bak
	mv spell_glue.tmp spell_glue.cc

.precious: spell_glue.cc

%.o: %.cc system.h
	$(CXX) -c $(CPPFLAGS) $(CXXFLAGS) $< -o $@
	@$(CXX) -MM $(CPPFLAGS) $(CXXFLAGS) $< -o .$*.d

TAGS:	system.h $(FILES_c) $(FILES_h)
	etags $(FILES_c) $(FILES_h)

-include $(FILES_d)
