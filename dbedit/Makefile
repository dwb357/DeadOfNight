BIN =		../bin
INSTALL_FLAGS =	-m 0775

FILES_cc =	main.cc			\
		ListEditor.cc 		\
		Object.cc		\
		ObjectAffect.cc		\
		ExtraDesc.cc		\
		Room.cc			\
		Exit.cc			\
		Mobile.cc		\
		Shop.cc			\
		Editors.cc		\
		Flags.cc		\
		Select.cc		\
		Simulator.cc		\
		YNDialog.cc		\
		diku.cc			\
		constants.cc		\
		misc.cc

FILES_h =	edit.h			\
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
		misc.h
	
FILES_o =	$(FILES_cc:.cc=.o)
FILES_d =	$(addprefix ., $(FILES_cc:.cc=.d))

OPT =		-O2 -m486
SYMS =		-g
CPPFLAGS =
CXXFLAGS =	$(OPT) $(SYMS) -Wall -fexternal-templates
LINKFLAGS =	$(OPT) $(SYMS)
LIBS =		-lncurses -lncurses++ -lncurses -lncurses++

all:	dbedit dbedit_s

dbedit:	$(FILES_o)
	$(CXX) $(LINKFLAGS) $(CXXFLAGS) -o $@ $(FILES_o) $(LIBS)

dbedit_s:$(FILES_o)
	$(CXX) $(LINKFLAGS) $(CXXFLAGS) -o $@ $(FILES_o) $(LIBS) -static

clean:
	-rm -f dbedit *.o .*.d *~

TAGS:	$(SRCS) $(HDRS)
	etags $(SRCS) $(HDRS)

%.o: %.cc
	$(CXX) -c $(CPPFLAGS) $(CXXFLAGS) $< -o $@
	@$(CXX) -MM $(CPPFLAGS) $(CXXFLAGS) $< -o .$*.d

install:$(BIN)/dbedit

$(BIN)/dbedit:	dbedit
	install $(BINSTALL_FLAGS) -s dbedit $(BIN)/dbedit

-include $(FILES_d)


