#
# Copr. 1994 David W. Berry -- All Rights Reserved
#
#  $Author: dwb $
#  $Date: 1995/10/30 05:11:35 $
#  $Revision: 1.14 $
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
OPTIMIZE = -O2
SYMBOLS = -g
LIBRARIES =
OTHER_CFLAGS =
CFLAGS = $(OPTIMIZE) $(SYMBOLS) $(SYS_CFLAGS) $(OTHER_CFLAGS)
CXXFLAGS = $(CFLAGS)
LDFLAGS = $(SYS_LDFLAGS)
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
	db.$C \
	db.object.$C \
	db.player.$C \
	db.relate.$C \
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
	occur.$C \
	newsaves.$C \
	page.$C \
	parse.$C \
	periodic.$C \
	recept.$C \
	sblock.$C \
	shop.$C \
	signals.$C \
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
	spell_par.$C \
	spells.$C \
	spelltab.$C \
	stats.$C \
	strstr.$C \
	track.$C \
	util_time.$C \
	utility.$C \
	weather.$C \
	whod.$C \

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
	occur.h \
	opinion.h \
	page.h \
	parse.h \
	periodic.h \
	race.h \
	recept.h \
	ringlog.h \
	sblock.h \
	shop.h \
	signals.h \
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
	track.h \
	trap.h \
	util_mem.h \
	util_num.h \
	util_str.h \
	util_time.h \
	utility.h \
	utils.h \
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

OTHER_FILES = Makefile opstart nightrun

ALL_FILES = $(HDRS) $(SYS_HDRS) $(SRCS) $(OTHER_FILES)

TAR_FILE = ../src.tar.z

all : dmserver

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

proto:
	protoize -kg $(SRCS)

TAGS: $(HDRS) $(SRCS) system.h
	etags $(SRCS) $(HDRS)

tar:
	tar cf - $(ALL_FILES) | gzip > $(TAR_FILE)

protect:
	chmod a-w $(ALL_FILES)

depend : $(HDRS) $(SRCS) system.h
	sed -e '/^# DO NOT DELETE THIS LINE/,$$d' < Makefile > makefile.temp
	echo "# DO NOT DELETE THIS LINE -- make depend depends on it." >> makefile.temp
	$(MAKEDEP) -MM $(SRCS) >> makefile.temp
	mv makefile.temp Makefile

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

%.c : RCS/%.c,v
	co $@
%.cc : RCS/%.cc,v
	co $@
%.h : RCS/%.h,v
	co $@
% : RCS/%,v
	co $@

# DO NOT DELETE THIS LINE -- make depend depends on it.
config.o: config.cc system.h structs.h list.h sstring.h events.h
Opinion.o: Opinion.cc config.h system.h structs.h list.h sstring.h events.h \
  race.h opinion.h db.h array.h multiclass.h comm.h utility.h util_mem.h utils.h \
  limits.h
actor.o: actor.cc config.h system.h structs.h list.h sstring.h events.h actor.h \
  utility.h ringlog.h
array.o: array.cc config.h system.h array.h structs.h list.h sstring.h events.h \
  util_mem.h
constants.o: constants.cc config.h system.h structs.h list.h sstring.h events.h \
  limits.h trap.h constants.h
db.mobile.o: db.mobile.cc config.h system.h structs.h list.h sstring.h events.h \
  db.h array.h comm.h handler.h limits.h race.h opinion.h hash.h wizlist.h \
  utility.h fight.h act.h spec.h cmdtab.h spelltab.h modify.h recept.h weather.h \
  spell_util.h multiclass.h constants.h board.h sound.h actor.h util_mem.h \
  utils.h mobact.h ringlog.h occur.h
db.o: db.cc config.h system.h structs.h list.h sstring.h events.h db.h array.h \
  comm.h handler.h limits.h race.h opinion.h hash.h wizlist.h utility.h fight.h \
  act.h spec.h cmdtab.h spelltab.h modify.h recept.h weather.h spell_util.h \
  multiclass.h constants.h board.h util_str.h shop.h hero.h vnum.h util_mem.h
db.object.o: db.object.cc config.h system.h structs.h list.h sstring.h events.h \
  db.h array.h comm.h handler.h limits.h race.h opinion.h hash.h wizlist.h \
  utility.h fight.h act.h spec.h cmdtab.h spelltab.h modify.h recept.h weather.h \
  spell_util.h multiclass.h constants.h board.h util_str.h sound.h util_mem.h \
  utils.h
db.player.o: db.player.cc config.h system.h structs.h list.h sstring.h events.h \
  db.h array.h race.h constants.h handler.h spelltab.h channels.h multiclass.h \
  util_num.h util_str.h utility.h spells.h hero.h vnum.h opinion.h track.h actor.h \
  util_mem.h utils.h limits.h
db.relate.o: db.relate.cc config.h system.h structs.h list.h sstring.h events.h \
  db.h array.h comm.h constants.h utility.h handler.h act.h multiclass.h trap.h \
  fight.h race.h util_mem.h utils.h limits.h occur.h
db.utility.o: db.utility.cc config.h system.h structs.h list.h sstring.h \
  events.h db.h array.h utility.h comm.h multiclass.h util_mem.h utils.h limits.h
db.world.o: db.world.cc config.h system.h structs.h list.h sstring.h events.h \
  db.h array.h comm.h hash.h handler.h find.h utility.h opinion.h spell_util.h \
  actor.h util_mem.h utils.h limits.h util_str.h
handler.o: handler.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h db.h array.h handler.h spells.h utility.h modify.h multiclass.h \
  constants.h spell_util.h act.h fight.h opinion.h race.h track.h interp.h \
  newsaves.h actor.h spelltab.h util_mem.h utils.h limits.h occur.h
hash.o: hash.cc config.h system.h structs.h list.h sstring.h events.h hash.h \
  util_mem.h
limits.o: limits.cc config.h system.h structs.h list.h sstring.h events.h \
  limits.h spells.h comm.h race.h constants.h multiclass.h utility.h db.h array.h \
  fight.h handler.h act.h recept.h spec.h utils.h
list.o: list.cc config.h system.h list.h structs.h sstring.h events.h util_mem.h \
  ringlog.h
memory.o: memory.cc config.h system.h util_mem.h ringlog.h
multiclass.o: multiclass.cc config.h system.h structs.h list.h sstring.h \
  events.h comm.h handler.h limits.h opinion.h race.h multiclass.h utility.h db.h \
  array.h utils.h
ringlog.o: ringlog.cc config.h system.h ringlog.h
sstring.o: sstring.cc config.h system.h structs.h list.h sstring.h events.h \
  util_str.h util_mem.h
util_num.o: util_num.cc config.h system.h structs.h list.h sstring.h events.h \
  utility.h
util_str.o: util_str.cc config.h system.h structs.h list.h sstring.h events.h \
  util_str.h util_mem.h utils.h limits.h utility.h
main.o: main.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  interp.h db.h array.h utility.h signals.h whod.h page.h modify.h editor.h \
  weather.h spell_util.h periodic.h mobact.h actor.h util_mem.h utils.h limits.h \
  util_time.h util_str.h ringlog.h
Heap.o: Heap.cc config.h system.h structs.h list.h sstring.h events.h heap.h \
  comm.h util_mem.h
Sound.o: Sound.cc config.h system.h structs.h list.h sstring.h events.h handler.h \
  db.h array.h comm.h utility.h utils.h limits.h
Trap.o: Trap.cc config.h system.h structs.h list.h sstring.h events.h spells.h \
  trap.h comm.h db.h array.h constants.h multiclass.h utility.h fight.h \
  spell_util.h opinion.h handler.h act.h recept.h magicutils.h race.h utils.h \
  limits.h
act.comm.o: act.comm.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h interp.h handler.h db.h array.h utility.h act.h multiclass.h util_str.h \
  find.h utils.h limits.h
act.info.o: act.info.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h handler.h interp.h db.h array.h spells.h limits.h race.h trap.h hash.h \
  utility.h multiclass.h act.h constants.h modify.h skills.h fight.h cmdtab.h \
  spelltab.h spell_util.h util_str.h find.h sblock.h hero.h vnum.h track.h \
  recept.h magicutils.h utils.h
act.move.o: act.move.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h interp.h handler.h db.h array.h spells.h trap.h act.h spell_util.h \
  utility.h constants.h multiclass.h casino.h util_str.h find.h race.h \
  magicutils.h utils.h limits.h
act.obj1.o: act.obj1.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h interp.h handler.h db.h array.h trap.h multiclass.h utility.h constants.h \
  act.h fight.h find.h util_str.h recept.h spells.h race.h utils.h limits.h occur.h
act.obj2.o: act.obj2.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h interp.h handler.h db.h array.h spells.h act.h utility.h constants.h \
  limits.h multiclass.h spelltab.h find.h periodic.h util_str.h race.h utils.h \
  magicutils.h
act.off.o: act.off.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h interp.h handler.h db.h array.h spells.h limits.h opinion.h race.h \
  multiclass.h casino.h fight.h utility.h act.h spell_util.h constants.h spec.h \
  spell_proc.h find.h util_str.h utils.h
act.other.o: act.other.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h handler.h db.h array.h spells.h limits.h act.h utility.h recept.h \
  constants.h multiclass.h fight.h modify.h spec.h spelltab.h cmdtab.h util_str.h \
  find.h interp.h ringlog.h race.h util_mem.h utils.h /usr/include/unistd.h
act.set.o: act.set.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h util_str.h multiclass.h utility.h find.h util_mem.h utils.h limits.h
act.social.o: act.social.cc config.h system.h structs.h list.h sstring.h \
  events.h comm.h handler.h db.h array.h utility.h multiclass.h find.h util_str.h \
  util_mem.h utils.h limits.h
act.wizard.o: act.wizard.cc config.h system.h structs.h list.h sstring.h \
  events.h comm.h interp.h handler.h db.h array.h spells.h limits.h heap.h hash.h \
  race.h multiclass.h constants.h utility.h act.h modify.h fight.h spelltab.h \
  board.h magicutils.h spec.h recept.h util_str.h find.h sblock.h periodic.h \
  spell_util.h hero.h vnum.h util_mem.h utils.h util_time.h util_num.h
block.o: block.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  db.h array.h utility.h multiclass.h smart_mobs.h block.h utils.h limits.h
board.o: board.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  db.h array.h board.h multiclass.h utility.h modify.h handler.h util_str.h \
  util_mem.h utils.h limits.h
casino.o: casino.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  utility.h util_str.h interp.h utils.h limits.h
channels.o: channels.cc config.h system.h structs.h list.h sstring.h events.h \
  channels.h db.h array.h util_str.h comm.h utility.h multiclass.h utils.h \
  limits.h
cmdtab.o: cmdtab.cc config.h system.h structs.h list.h sstring.h events.h parse.h \
  cmdtab.h channels.h act.h track.h whod.h
comm.o: comm.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  handler.h db.h array.h utility.h whod.h editor.h page.h weather.h fight.h \
  spell_util.h modify.h multiclass.h signals.h board.h util_str.h act.h recept.h \
  interp.h util_mem.h utils.h limits.h
editor.o: editor.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  modify.h utility.h act.h util_str.h interp.h util_mem.h utils.h limits.h
engine.o: engine.cc config.h system.h structs.h list.h sstring.h events.h fight.h \
  spells.h engine.h spelltab.h utility.h act.h util_num.h skills.h utils.h \
  limits.h
enginit.o: enginit.cc config.h system.h spells.h engine.h structs.h list.h \
  sstring.h events.h spelltab.h multiclass.h db.h array.h utils.h limits.h
englogic.o: englogic.cc config.h system.h constants.h structs.h list.h sstring.h \
  events.h fight.h engine.h spelltab.h spell_util.h spells.h db.h array.h \
  utility.h multiclass.h handler.h race.h utils.h limits.h
engprecall.o: engprecall.cc config.h system.h structs.h list.h sstring.h \
  events.h fight.h spells.h comm.h engine.h spelltab.h utility.h spell_proc.h \
  multiclass.h act.h handler.h magicutils.h utils.h limits.h
events.o: events.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  utility.h util_str.h ringlog.h util_mem.h
fight.o: fight.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  handler.h db.h array.h spells.h fight.h utility.h recept.h magicutils.h \
  opinion.h multiclass.h limits.h act.h spec.h spell_util.h constants.h mobact.h \
  spelltab.h channels.h util_str.h interp.h race.h hero.h vnum.h ringlog.h \
  newsaves.h actor.h skills.h util_mem.h utils.h occur.h
find.o: find.cc config.h system.h structs.h list.h sstring.h events.h db.h array.h \
  find.h utility.h util_str.h multiclass.h utils.h limits.h
hero.o: hero.cc config.h system.h structs.h list.h sstring.h events.h db.h array.h \
  race.h constants.h multiclass.h util_str.h hero.h vnum.h util_mem.h utils.h \
  limits.h utility.h
interp.o: interp.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  interp.h db.h array.h limits.h race.h board.h act.h utility.h cmdtab.h \
  multiclass.h handler.h page.h recept.h util_str.h fight.h spells.h ringlog.h \
  periodic.h actor.h util_mem.h utils.h
magic.o: magic.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  spells.h handler.h limits.h db.h array.h utility.h fight.h spell_util.h \
  multiclass.h act.h trap.h magicutils.h opinion.h constants.h newsaves.h \
  spelltab.h util_str.h recept.h race.h periodic.h spell_proc.h find.h vnum.h \
  utils.h
magicutils.o: magicutils.cc config.h system.h structs.h list.h sstring.h \
  events.h comm.h spells.h handler.h limits.h multiclass.h utility.h fight.h db.h \
  array.h act.h utils.h
mobact.o: mobact.cc config.h system.h structs.h list.h sstring.h events.h \
  handler.h db.h array.h comm.h opinion.h trap.h spells.h act.h multiclass.h \
  fight.h utility.h constants.h mobact.h hash.h skills.h util_str.h track.h \
  sound.h actor.h ringlog.h race.h util_mem.h utils.h limits.h
modify.o: modify.cc config.h system.h structs.h list.h sstring.h events.h \
  handler.h db.h array.h comm.h editor.h multiclass.h recept.h act.h utility.h \
  modify.h find.h util_str.h constants.h interp.h util_mem.h utils.h limits.h
occur.o: occur.cc config.h system.h structs.h list.h sstring.h events.h occur.h \
  utils.h limits.h db.h array.h
newsaves.o: newsaves.cc config.h system.h structs.h list.h sstring.h events.h \
  newsaves.h utility.h multiclass.h utils.h limits.h spelltab.h
page.o: page.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  utility.h multiclass.h db.h array.h recept.h util_str.h util_mem.h utils.h \
  limits.h
parse.o: parse.cc config.h system.h structs.h list.h sstring.h events.h parse.h \
  utility.h util_str.h util_mem.h
periodic.o: periodic.cc config.h system.h structs.h list.h sstring.h events.h \
  utility.h db.h array.h race.h spells.h multiclass.h util_num.h fight.h limits.h \
  comm.h spell_util.h periodic.h handler.h magicutils.h constants.h utils.h
recept.o: recept.cc config.h system.h structs.h list.h sstring.h events.h db.h \
  array.h recept.h utility.h comm.h spec.h race.h util_str.h magicutils.h \
  multiclass.h handler.h act.h interp.h hero.h vnum.h util_mem.h utils.h limits.h
sblock.o: sblock.cc config.h system.h structs.h list.h sstring.h events.h \
  modify.h util_mem.h
shop.o: shop.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  handler.h db.h array.h act.h utility.h multiclass.h constants.h spec.h shop.h \
  find.h util_str.h race.h util_mem.h utils.h limits.h
signals.o: signals.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h utility.h signals.h
skill_cleric.o: skill_cleric.cc config.h system.h structs.h list.h sstring.h \
  events.h utils.h limits.h comm.h skills.h spells.h handler.h utility.h \
  util_num.h constants.h multiclass.h magicutils.h
skill_druid.o: skill_druid.cc config.h system.h structs.h list.h sstring.h \
  events.h skills.h spells.h utils.h limits.h race.h util_str.h comm.h db.h array.h \
  find.h handler.h util_num.h utility.h fight.h vnum.h
skill_paladin.o: skill_paladin.cc config.h system.h structs.h list.h sstring.h \
  events.h race.h skills.h spells.h utils.h limits.h db.h array.h comm.h util_num.h \
  utility.h spell_proc.h fight.h handler.h
skill_psi.o: skill_psi.cc config.h system.h structs.h list.h sstring.h events.h \
  race.h skills.h spells.h utils.h limits.h spell_util.h comm.h utility.h \
  newsaves.h opinion.h fight.h magicutils.h util_str.h find.h db.h array.h \
  spelltab.h handler.h vnum.h act.h constants.h
skill_ranger.o: skill_ranger.cc config.h system.h structs.h list.h sstring.h \
  events.h race.h spells.h skills.h comm.h utils.h limits.h util_str.h find.h db.h \
  array.h track.h util_num.h constants.h newsaves.h fight.h utility.h handler.h \
  magicutils.h multiclass.h act.h opinion.h spell_util.h
skill_shifter.o: skill_shifter.cc config.h system.h structs.h list.h sstring.h \
  events.h spells.h util_str.h handler.h comm.h utils.h limits.h skills.h \
  utility.h util_num.h act.h db.h array.h magicutils.h fight.h find.h newsaves.h \
  spell_util.h
skill_thief.o: skill_thief.cc config.h system.h structs.h list.h sstring.h \
  events.h race.h spells.h skills.h utils.h limits.h comm.h fight.h constants.h \
  utility.h newsaves.h db.h array.h handler.h util_str.h act.h opinion.h find.h \
  interp.h multiclass.h occur.h
skill_util.o: skill_util.cc config.h system.h structs.h list.h sstring.h \
  events.h spells.h spell_proc.h utils.h limits.h util_num.h skills.h spelltab.h \
  utility.h constants.h comm.h fight.h util_str.h
skill_warrior.o: skill_warrior.cc config.h system.h structs.h list.h sstring.h \
  events.h race.h spells.h comm.h handler.h hash.h db.h array.h interp.h fight.h \
  utility.h constants.h multiclass.h skills.h parse.h spell_util.h act.h \
  magicutils.h spelltab.h newsaves.h spell_proc.h trap.h util_str.h find.h \
  track.h vnum.h opinion.h utils.h limits.h occur.h
smart_mobs.o: smart_mobs.cc config.h system.h structs.h list.h sstring.h \
  events.h spells.h engine.h spelltab.h smart_mobs.h spec.h multiclass.h utils.h \
  limits.h
spec_ass.o: spec_ass.cc config.h system.h structs.h list.h sstring.h events.h \
  db.h array.h spec.h utility.h shop.h board.h smart_mobs.h util_mem.h
spec_ast.o: spec_ast.cc config.h system.h engine.h structs.h list.h sstring.h \
  events.h spelltab.h spells.h smart_mobs.h multiclass.h spec.h db.h array.h \
  comm.h find.h util_str.h utility.h act.h handler.h periodic.h utils.h limits.h
spec_bre.o: spec_bre.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h spells.h db.h array.h spell_proc.h utility.h util_num.h multiclass.h \
  act.h utils.h limits.h
spec_dm.o: spec_dm.cc config.h system.h structs.h list.h sstring.h events.h db.h \
  array.h comm.h find.h spec.h spells.h util_str.h constants.h utility.h \
  multiclass.h act.h util_num.h utils.h limits.h util_mem.h
spec_gm.o: spec_gm.cc config.h system.h structs.h list.h sstring.h events.h db.h \
  array.h comm.h find.h spec.h spells.h util_str.h constants.h utility.h \
  multiclass.h act.h util_num.h utils.h limits.h util_mem.h engine.h spelltab.h \
  hero.h vnum.h
spec_mobs.o: spec_mobs.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h db.h array.h find.h spells.h constants.h spec.h interp.h area.h opinion.h \
  fight.h race.h spelltab.h utility.h act.h spell_proc.h multiclass.h util_str.h \
  handler.h spell_util.h skills.h recept.h trap.h hero.h vnum.h track.h periodic.h \
  utils.h limits.h util_mem.h smart_mobs.h
spec_obj.o: spec_obj.cc config.h system.h structs.h list.h sstring.h events.h \
  db.h array.h find.h comm.h spells.h util_str.h handler.h multiclass.h act.h \
  hero.h vnum.h utils.h limits.h interp.h utility.h
spec_rooms.o: spec_rooms.cc config.h system.h structs.h list.h sstring.h \
  events.h db.h array.h comm.h interp.h util_str.h multiclass.h act.h utility.h \
  util_num.h recept.h utils.h limits.h find.h spell_util.h
spec_utils.o: spec_utils.cc config.h system.h structs.h list.h sstring.h \
  events.h constants.h db.h array.h comm.h find.h multiclass.h act.h util_num.h \
  utils.h limits.h utility.h spelltab.h fight.h spells.h
spell_par.o: spell_par.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h db.h array.h spells.h handler.h multiclass.h spelltab.h constants.h \
  utility.h fight.h act.h sound.h spec.h modify.h find.h periodic.h util_str.h \
  race.h utils.h limits.h util_mem.h
spells.o: spells.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  db.h array.h interp.h spells.h handler.h spell_proc.h spell_util.h multiclass.h \
  act.h constants.h find.h spelltab.h utility.h util_str.h magicutils.h utils.h \
  limits.h
spelltab.o: spelltab.cc config.h system.h structs.h list.h sstring.h events.h \
  spells.h parse.h spelltab.h spell_proc.h eng_procs.h util_mem.h
stats.o: stats.cc config.h system.h structs.h list.h sstring.h events.h comm.h \
  fight.h stats.h util_str.h interp.h
strstr.o: strstr.cc config.h system.h
track.o: track.cc config.h system.h structs.h list.h sstring.h events.h track.h \
  db.h array.h hash.h constants.h util_str.h comm.h utils.h limits.h util_mem.h
util_time.o: util_time.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h util_str.h util_time.h
utility.o: utility.cc config.h system.h structs.h list.h sstring.h events.h \
  spells.h race.h db.h array.h opinion.h comm.h hash.h area.h multiclass.h \
  handler.h fight.h constants.h act.h trap.h mobact.h sound.h magicutils.h \
  recept.h spell_proc.h spelltab.h channels.h util_str.h track.h hero.h vnum.h \
  utils.h limits.h util_mem.h utility.h
weather.o: weather.cc config.h system.h structs.h list.h sstring.h events.h \
  comm.h handler.h db.h array.h weather.h multiclass.h fight.h interp.h util_mem.h \
  utils.h limits.h utility.h
whod.o: whod.cc config.h system.h structs.h list.h sstring.h events.h utils.h \
  limits.h multiclass.h comm.h db.h array.h util_str.h utility.h
db.stubs.o: db.stubs.cc config.h system.h structs.h list.h sstring.h events.h \
  utility.h track.h utils.h limits.h
