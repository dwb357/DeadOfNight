#ifndef __HELP_H
#define __HELP_H
#ifndef __string_h
#include "sstring.h"
#endif
/*
 * Help file stuff
 */

#if !defined(__GNUC__)
typedef ubyte bool;
#endif

#ifndef CONFIG_H
#include "config.h"
#endif

#include <vector>

class DOMNode;

class syntaxItem {
	public:
	int getMinTrust() {
	  return minTrust;
	}
	sstring_t getSyntax() {
	  return syntax;
	}
	syntaxItem(void) {
	  minTrust=-1;
	  syntax="";
	}
	syntaxItem(sstring_t str) {
	  minTrust=-1;
	  syntax=str;
	}
	syntaxItem(sstring_t str, int mT) {
	  minTrust=mT;
	  syntax=str;
	}
	private:
	  int minTrust;
	  sstring_t syntax;
};
	  
class lvlItem {
 public:
  int getMinTrust() {
    return minTrust;
  }
  sstring_t getClass() {
    return clss;
  }
  lvlItem(sstring_t cls, int mint ) {
    clss=cls;
    minTrust=mint;
  }
 private:
  sstring_t clss;
  int minTrust;
};

class trustDesc {
  public:
	int getMinTrust() {
	  return minTrust;
	}
	sstring_t getDescription() {
	  return description;
	}

	trustDesc(sstring_t descr, int mint) {
		description=descr;
		minTrust=mint;
	}

  private:
	sstring_t description;
	int minTrust;
};

class help_data {
 public:
  help_data(void);
  help_data(DOMNode* aNode );
  ~help_data(void) {
        descs.clear();
        kwords.clear();
        sas.clear();
  }

  int minTrust(void);

  void InitHelp(void);

  void Kill(void);
  void AddHelp(help_data* hd);

  void addSeealso(sstring_t);
  void addDescription(sstring_t,int);
  void addKeyword(sstring_t);
  trustDesc getTrustDesc(int);
  int descCount();
  sstring_t getSeealso(int);
  int keywordCount();
  sstring_t getKeyword(int);
  int syntaxCount();
  syntaxItem getSyntaxItem(int);
  lvlItem getLvlItem(int);
  int lvlCount();
  sstring_t getMana(int);
  int manaCount();
  sstring_t getMove(int);
  int moveCount();
  sstring_t getRace(int);
  int raceCount();
  sstring_t getType(int);
  int typeCount();
  sstring_t getDuration(int);
  int durationCount();
  sstring_t getDamage(int);
  int damageCount();
 private:
  vector<sstring_t> kwords;
  vector<trustDesc> descs;
  vector<sstring_t> sas;
  vector<syntaxItem> syntaxes;
  vector<lvlItem> lvlItems;
  vector<sstring_t> manas;
  vector<sstring_t> moves;
  vector<sstring_t> races;
  vector<sstring_t> types;
  vector<sstring_t> durations;
  vector<sstring_t> damages;
  int entryMinTrust;
};

#endif
