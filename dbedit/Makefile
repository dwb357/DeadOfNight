BIN=	../bin
BINSTALL_FLAGS = -m 0775

SRCS =	main.cc ListEditor.cc 				\
	Object.cc ObjectAffect.cc ExtraDesc.cc		\
	Room.cc Exit.cc					\
	Mobile.cc					\
	Shop.cc						\
	Editors.cc Flags.cc Select.cc			\
	Simulator.cc					\
	YNDialog.cc					\
	diku.cc constants.cc CursesW.cc misc.cc

HDRS =	edit.h			\
	diku.h			\
	Object.h		\
	Room.h			\
	Mobile.h		\
	Shop.h			\
	ExtraDesc.h		\
	Exit.h			\
	Editors.h		\
	Flags.h			\
	Select.h		\
	ListEditor.h		\
	ObjectAffect.h		\
	Simulator.h		\
	YNDialog.h		\
	constants.h 		\
	CursesW.h		\
	misc.h
	
OBJS =	$(SRCS:.cc=.o)

OPT =	-O2 -m486
SYMS =	-g
CXXFLAGS =	$(OPT) $(SYMS) -Wall -fexternal-templates
LINKFLAGS =	$(OPT) $(SYMS)

dbedit:	$(OBJS)
	g++ $(CXXFLAGS) $(LINKFLAGS) -o $@ $(OBJS) -lg++ -lncurses -ltermcap

clean:
	-rm -f edit *.o Depends *~

Depends:$(SRCS) $(HDRS)
	g++ -M $(CXXFLAGS) $(SRCS) > Depends

TAGS:	$(SRCS) $(HDRS)
	etags $(SRCS) $(HDRS)

install:$(BIN)/dbedit

$(BIN)/dbedit:	dbedit
	install $(BINSTALL_FLAGS) -s dbedit $(BIN)/dbedit

-include Depends

