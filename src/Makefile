#
# Copr. 1994-2002 David W. Berry -- All Rights Reserved
#
#  $Author: dwb $
#  $Date: 2002/10/31 17:30:43 $
#  $Revision: 1.111 $
#

ifndef gcc3
gcc3=true
endif

SRCDIR		=
BINDIR		= ../bin/
LIBDIR		= ../lib/
INCDIR		=

BINS		= dmserver
SCRS		=
PROGS		= $(BINS) $(SCRS)

include ../make.config

#
# target names
#
LIB		= $(OBJDIR)db.a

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
	XMLDump.cc \
	XMLErrorHandler.cc \
	XMLParser.cc \
	XMLWriter.cc

## all the source files we use
FILES_c =  \
	dmserver.cc \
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
	legend.cc \
	magic.cc \
	magicutils.cc \
	mobact.cc \
	modify.cc \
	ns.cc \
	occur.cc \
	newsaves.cc \
	page.cc \
	parse.cc \
	periodic.cc \
	process.cc \
	recept.cc \
	relate.cc \
	sblock.cc \
	security.cc \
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
	skill_vampire.cc \
	skill_warrior.cc \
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
	util_time.cc \
	utility.cc \
	weather.cc \
	whod.cc \
	CGuild.cc \
	$(DB_C) \

## headers
FILES_h = \
	act.h \
	actor.h \
	area.h \
	board.h \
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
	gdbm_helper.h \
	handler.h \
	heap.h \
	hero.h \
	interp.h \
	legend.h \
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
	security.h \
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
	XMLDump.h \
	XMLErrorHandler.h \
	XMLParser.h \
	XMLTranscode.h \
	XMLWriter.h

SYS_HDRS = \
	s-cygwin_nt-5.0.h \
	s-darwin.h \
	s-linux.h \
	s-osf1.h

##
DB_O =	$(addprefix $(OBJDIR),$(DB_C:.cc=.o) db.stubs.o)

FILES_d = $(addprefix $(OBJDIR),$(FILES_c:.cc=.d) db.stubs.d)
ifeq ($(mudjava),true)
endif

FILES_o = $(addprefix $(OBJDIR),$(FILES_c:.cc=.o))

ifeq ($(mudjava),true)
CLASSDIR	= com/greenwing/mud
CLASSES_zip	= /usr/local/jdk/lib/classes.zip
MUDJAVA_java =	\
		MudException.java \
		MudData.java \
		Room.java \
		Thing.java \
		Mobile.java \
		Special.java \
		CharSpecial.java \
		Slapper.java
MUDJAVA_cc =	com_greenwing_mud_Mobile.cc \
		com_greenwing_mud_Room.cc \
		com_greenwing_mud_Special.cc \
		com_greenwing_mud_Thing.cc
MUDJAVA_class =	$(addprefix $(CLASSDIR), $(MUDJAVA_java:.java=.class))
MUDJAVA_h =	$(MUDJAVA_cc:.cc=.h)
MUDJAVA_o =	$(addprefix $(OBJDIR),$(MUDJAVA_cc:.cc=.o))
MUDJAVA_zip =	classes.zip
FILES_c +=	java.cc
CXXFLAGS +=	-DJAVA -I/usr/local/include/kaffe
LIBRARIES +=	-lkaffevm
FILES_o +=	$(addprefix $(OBJDIR),$(MUDJAVA_cc:.cc=.o))
FILES_d +=	$(addprefix $(OBJDIR),$(MUDJAVA_cc:.cc=.d))
INSTALLJAVA =	$(LIBDIR) $(LIBDIR)classes.zip $(MUDJAVA_h)
endif

all: $(OBJDIR) $(MUDJAVA_zip) $(MUDJAVA_h) $(OBJDIR)dmserver $(LIB) $(MUDJAVA_zip)

java: $(MUDJAVA_zip) $(MUDJAVA_h)

install: all $(INSTALLJAVA) $(INST_BIN)

$(LIBDIR)classes.zip: classes.zip
	install classes.zip $(LIBDIR)

$(OBJDIR)dmserver: $(FILES_o) $(DEPS)

$(LIB) : $(DB_O)
	rm -f $@
	ar cq $@ $(DB_O)
	$(RANLIB) $(LIB)

clean: 
	rm -rf $(OBJDIR)*.o gc/*.o
	rm -rf $(OBJDIR)dmserver $(LIB) system.h
	rm -rf $(MUDJAVA_zip) com $(MUDJAVA_h)

distclean : 
	rm -rf $(OBJDIR) gc
	rm -rf $(OBJDIR)dmserver $(LIB) system.h
	rm -rf $(MUDJAVA_zip) com $(MUDJAVA_h)

system.h :  $(SYS_HEADER)
	rm -f system.h
	ln -s $(SYS_HEADER) system.h

spell_glue.inc: MakeSpellGlue spell_list
	$(PERL) ./MakeSpellGlue spell_list > spell_glue.inc

$(OBJDIR)spell_glue.o: spell_glue.cc spell_glue.inc

include ../make.rules

TAGS:	system.h $(FILES_c) $(FILES_h)
	etags $(FILES_c) $(FILES_h)

-include $(wildcard $(OBJDIR)*.d)
