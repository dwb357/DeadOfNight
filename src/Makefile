#
# Copr. 1994-9 David W. Berry -- All Rights Reserved
#
#  $Author: dwb $
#  $Date: 2002/05/19 07:49:15 $
#  $Revision: 1.101 $
#

# options to be set either by uncommenting or on the command line
#gc=true
#prof=true
#leaks=true
#mudjava=true
#gcc3=true

#
# Basic Options
#
PROF		:=
OPT		:= -O2
SYM		:= -g
SYS		:= -Wall -Wno-switch -fexceptions
JOBS		:= -pipe
INCS		:= 
DEFS		:=
LSYS		:=
DEPS		:=
OBJDIR		:= obj

BINSTALL_FLAGS	= -m 0775

UNAME		= $(shell uname | tr \[:upper:\] \[:lower:\])

SYS_HEADER	= s-$(UNAME).h
SYS_LDFLAGS	=
LIBRARIES	= -lcrypt

## for PC running RedHat Linux 5.0 (with glibc2)
ifeq ($(UNAME), linux)
OTHER_CFLAGS	+= -mcpu=i586
LIBRARIES	+= -lgdbm
endif

## Apple OSX/Darwin
ifeq ($(UNAME), darwin)
endif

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

ifeq ($(gcc3), true)
CC		= gcc3
CXX		= g++3
OBJDIR		:= $(OBJDIR)_3
endif
 
#
# composite options
#
CFLAGS		:= $(INCS) $(OPT) $(SYM) $(PROF) $(SYS) $(JOBS) $(OTHER_CFLAGS)
CXXFLAGS	:= $(CFLAGS)
CPPFLAGS	:= $(DEFS)
LDFLAGS		:= $(SYM) $(PROF) $(LSYS)

#
# target names
#
LIB		= $(OBJDIR)/db.a
BINS		= dmserver
SCRS		= autorun
PROGS		= $(BINS) $(SCRS)
BINDIR		= ../bin/
INST_BIN	= $(addprefix $(BINDIR), $(PROGS))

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

SYS_HDRS = \
	s-aux.h \
	s-hpux.h \
	s-linux.h \
	s-sparc.h \
	s-ultrix.h

##
DB_O =	$(addprefix $(OBJDIR)/,$(DB_C:.cc=.o) db.stubs.o)

FILES_d = $(addprefix $(OBJDIR)/,$(FILES_c:.cc=.d) db.stubs.d)
ifeq ($(mudjava),true)
endif

FILES_o = $(addprefix $(OBJDIR)/,$(FILES_c:.cc=.o))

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
MUDJAVA_class =	$(addprefix $(CLASSDIR)/, $(MUDJAVA_java:.java=.class))
MUDJAVA_h =	$(MUDJAVA_cc:.cc=.h)
MUDJAVA_o =	$(addprefix $(OBJDIR)/,$(MUDJAVA_cc:.cc=.o))
MUDJAVA_zip =	classes.zip
FILES_c +=	java.cc
CXXFLAGS +=	-DJAVA -I/usr/local/include/kaffe
LIBRARIES +=	-lkaffevm
LIBDIR =	../lib
FILES_o +=	$(addprefix $(OBJDIR)/,$(MUDJAVA_cc:.cc=.o))
FILES_d +=	$(addprefix $(OBJDIR)/,$(MUDJAVA_cc:.cc=.d))
INSTALLJAVA =	$(LIBDIR) $(LIBDIR)/classes.zip $(MUDJAVA_h)
endif

all: $(OBJDIR) $(MUDJAVA_zip) $(MUDJAVA_h) $(OBJDIR)/dmserver $(LIB) $(MUDJAVA_zip)

java: $(MUDJAVA_zip) $(MUDJAVA_h)

install: $(OBJDIR) $(INSTALLJAVA) $(INST_BIN) $(LIB)

$(OBJDIR) $(LIBDIR):
	install -d $(OBJDIR)

$(BINDIR)% : %.sh
	install $(BINSTALL_FLAGS) $< $@

$(LIBDIR)/classes.zip: classes.zip
	install classes.zip $(LIBDIR)

$(BINDIR)% : %
	strip $< -o $@
	chmod 775 $@

$(OBJDIR)/dmserver : $(FILES_o) $(DEPS)
	$(CXX) $(LDFLAGS) -o $@ $(FILES_o) $(LIBRARIES)

$(LIB) : $(DB_O)
	rm -f $@
	ar cq $@ $(DB_O)

clean : 
	rm -rf obj gc
	rm -rf dmserver $(LIB) system.h
	rm -rf $(MUDJAVA_zip) com $(MUDJAVA_h)

system.h :  $(SYS_HEADER)
	rm -f system.h
	ln -s $(SYS_HEADER) system.h

spell_glue.inc: MakeSpellGlue spell_list
	./MakeSpellGlue spell_list > spell_glue.inc

$(OBJDIR)/spell_glue.o: spell_glue.cc spell_glue.inc

vpath %.o	$(OBJDIR)
vpath %		$(OBJDIR)
vpath %.java	.
vpath %.class	$(CLASSDIR)

$(OBJDIR)/%.o:	%.cc system.h
	$(CXX) -c -o $@ $(CPPFLAGS) $(CXXFLAGS) $<
	@$(CXX) -MM $(CPPFLAGS) $(CXXFLAGS) $< | \
		sed -e 's/\(.*:\)/$(OBJDIR)\/&/' > $(OBJDIR)/$*.d

$(MUDJAVA_zip):	$(MUDJAVA_java)
	rm -f $(MUDJAVA_zip)
	javac -d . -classpath .:$(CLASSES_zip) $(MUDJAVA_java)
	zip -q0 $(MUDJAVA_zip) $(MUDJAVA_class)

$(CLASSDIR)/%.class: %.java
	javac -d . -classpath .:$(CLASSES_zip) $<
	guavac -d . -M -classpath .:$(CLASSES_zip) $< > $(OBJDIR)/$*.d

com_greenwing_mud_%.h:	$(CLASSDIR)/%.class
	kaffeh -jni -classpath .:/usr/local/share/kaffe/Klasses.jar $(<:.class=)

TAGS:	system.h $(FILES_c) $(FILES_h)
	etags $(FILES_c) $(FILES_h)

-include $(OBJDIR)/*.d
