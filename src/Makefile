#
# Copr. 1994 David W. Berry -- All Rights Reserved
#
#  $Author: dwb $
#  $Date: 1998/12/27 09:02:25 $
#  $Revision: 1.74 $
#

#gc=true
#prof=true
#leaks=true

#
# Basic Options
#
PROF		:=
OPT		:= -O2
SYM		:= -g
SYS		:= -Wall -Wno-switch -Wno-unused -fexceptions
JOBS		:= -pipe
INCS		:= 
DEFS		:=
LSYS		:=
DEPS		:=

## for PC running RedHat Linux 5.0 (with glibc2)
OTHER_CFLAGS	+= -m486 
SYS_HEADER	= s-linux.h
SYS_LDFLAGS	=
LIBRARIES	= -lcrypt
BINSTALL_FLAGS	= -m 0775
OBJDIR		= obj

ifeq ($(efence), true)
LIBRARIES	+= -lefence
endif

ifeq ($(leaks), true)
LIBRARIES	+= ../gc/gc.a
DEPS		+= ../gc/gc.a
DEFS		+= -DUSE_GC
OBJDIR		= gc
endif

ifeq ($(gc), true)
LIBRARIES	+= -lgc
DEFS		+= -DUSE_GC
INCS		+= -I../gc
OBJDIR		= gc
endif

ifeq ($(prof), true)
PROF		= -pg
OBJDIR		= prof
endif
 
#
# composite options
#
CFLAGS		:= $(INCS) $(OPT) $(SYM) $(PROF) $(SYS) $(JOBS)
CXXFLAGS	:= $(CFLAGS)
CPPFLAGS	:= $(DEFS)
LDFLAGS		:= $(SYM) $(PROF) $(LSYS)

#
# target names
#
LIB		= db.a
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
	constants.cc \
	db.game.cc \
	db.mobile.cc \
	db.object.cc \
	db.player.cc \
	db.relate.cc \
	db.script.cc \
	db.utility.cc \
	db.world.cc \
	handler.cc \
	limits.cc \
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
	skill_vampire.cc \
	smart_mobs.cc \
	spec.cc \
	spec_ass.cc \
	spec_ast.cc \
	spec_bre.cc \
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
	heap.h \
	hero.h \
	interp.h \
	regen.h \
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
DB_O =	$(addprefix $(OBJDIR)/,$(DB_C:.cc=.o) db.stubs.o)

FILES_d = $(addprefix $(OBJDIR)/,$(FILES_c:.cc=.d) db.stubs.d)
FILES_o = $(addprefix $(OBJDIR)/,$(FILES_c:.cc=.o))

all : $(OBJDIR) $(OBJDIR)/dmserver $(OBJDIR)/$(LIB)

install: $(INST_BIN) $(LIB)

$(OBJDIR):
	install -d $(OBJDIR)

$(BINDIR)% : %.sh
	install $(BINSTALL_FLAGS) $< $@

$(BINDIR)% : %
	strip $< -o $@
	chmod 775 $@

$(OBJDIR)/dmserver : $(FILES_o) $(DEPS)
	$(CXX) $(LDFLAGS) -o $@ $(FILES_o) $(LIBRARIES)

$(LIB):	$(OBJDIR)/$(LIB)
	install $(OBJDIR)/$(LIB) $(LIB)

$(OBJDIR)/$(LIB) : $(DB_O)
	rm -f $@
	ar cq $@ $(DB_O)

clean : 
	rm -rf obj gc
	rm -f dmserver $(LIB) system.h

system.h :  $(SYS_HEADER)
	rm -f system.h
	ln -s $(SYS_HEADER) system.h

spell_glue.inc: MakeSpellGlue spell_list
	./MakeSpellGlue spell_list > spell_glue.inc

spell_glue.o: spell_glue.cc spell_glue.inc

vpath %.o	$(OBJDIR)
vpath %		$(OBJDIR)

$(OBJDIR)/%.o:	%.cc system.h
	$(CXX) -c -o $@ $(CPPFLAGS) $(CXXFLAGS) $<
	@$(CXX) -MM $(CPPFLAGS) $(CXXFLAGS) $< | \
		sed -e 's/\(.*:\)/$(OBJDIR)\/&/' > $(OBJDIR)/$*.d

TAGS:	system.h $(FILES_c) $(FILES_h)
	etags $(FILES_c) $(FILES_h)

-include $(FILES_d)
