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

#include <vector>
#include <xercesc/dom/DOM.hpp>
#include <xercesc/util/XMLUniDefs.hpp>
#include "XMLTranscode.h"
#include "XMLParser.h"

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


  void InitHelp(void);

  void Kill(void);
  void AddHelp(help_data* hd);

  void addSeealso(sstring_t sa);
  void addDescription(sstring_t descr, int minTrust);
  void addKeyword(sstring_t keyword);
  trustDesc getTrustDesc(int d);
  int descCount();
  sstring_t getSeealso(int sal);
  int keywordCount();
  sstring_t getKeyword(int kw);
 private:
  /* all the full keywords */
  vector<sstring_t> kwords;
  vector<trustDesc> descs;
  vector<sstring_t> sas;
};

#endif
