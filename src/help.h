#ifndef __HELP_H
#define __HELP_H

/*
 * Help file stuff
 */

#include "system.h"
#include "sstring.h"
#include "values.h"
#include "parse.h"
#include "sblock.h"

#include <vector>

class DOMNode;


class syntaxItem {
public:
    syntaxItem(const sstring_t& str = "", int mT = 0);

    int getMinTrust(void) const;
    const sstring_t& getSyntax(void) const;

private:
    int minTrust;
    sstring_t syntax;
};

class trustDesc {
public:
    trustDesc(sstring_t descr = "", int mint = 0);

    int getMinTrust(void) const;
    const sstring_t& getDescription(void) const;

private:
    sstring_t description;
    int minTrust;
};
class helpMatch;
class help_data {
public:
    help_data(void);
    ~help_data(void) {}

    int minTrust(void) const;

    static void InitHelp(void);
    static void Kill(void);
    static void AddHelp(help_data* hd);
    static void ParseXMLhelp_entry(DOMNode*,help_data*);

    void addSeealso(const sstring_t&);
    void addDescription(const sstring_t&, int = 0);
    void addKeyword(const sstring_t&);
    void addSyntax(const sstring_t&, int = 0);
    void addLevel(int, const sstring_t&);
    void setType( const sstring_t& );
    void setMana( const sstring_t& );
    void setMove( const sstring_t& );
    void setDamage( const sstring_t& );
    void setDuration( const sstring_t& );
    void addRace(const sstring_t& );
    void setInst( const sstring_t& );

    void setGcmd( uqword );
    uqword getGcmd();

    void setMinTrust( int );

    int descCount(void) const;
    const trustDesc& getTrustDesc(int) const;

    int seeAlsoCount(void) const;
    const sstring_t& getSeealso(int) const;

    int keywordCount(void) const;
    const sstring_t& getKeyword(int) const;

    int syntaxCount(void) const;
    const syntaxItem& getSyntaxItem(int) const;

    const sstring_t& getMana(void) const;

    const sstring_t& getMove(void) const;

    int raceCount(void) const;
    const sstring_t& getRace(int) const;

    const sstring_t& getType(void) const;

    const sstring_t& getDuration(void) const;

    const sstring_t& getDamage(void) const;

    const sstring_t& getInst(void) const;

    string_block display_help( char_data* );

private:
    vector<sstring_t> kwords;
    vector<trustDesc> descs;
    vector<sstring_t> sas;
    vector<syntaxItem> syntaxes;
    int minLevel[NCLASS];
    sstring_t mana;
    sstring_t move;
    vector<sstring_t> races;
    sstring_t type;
    sstring_t duration;
    sstring_t damage;
    sstring_t inst;
    int entryMinTrust;
    uqword gcmd;
};

class helpMatch {
public:
       	helpMatch(const sstring_t& key = "", help_data* hd = NULL);
	bool operator==(const helpMatch&);
	help_data* getHelpData() { return helpdata; }
        sstring_t getKeyword() { return keyword; }
private:
	sstring_t keyword;
	help_data* helpdata;
};

inline bool helpMatch::operator==(const helpMatch& hm) {
	return (this->helpdata == hm.helpdata);
}

inline helpMatch::helpMatch(const sstring_t& key, help_data* hd ) {
	keyword = key;
	helpdata = hd;
}

inline syntaxItem::syntaxItem(const sstring_t& str, int mt)
    : syntax(str)
{
    minTrust = mt;
}

inline int syntaxItem::getMinTrust(void) const
{
    return minTrust;
}

inline const sstring_t& syntaxItem::getSyntax(void) const
{
    return syntax;
}

inline trustDesc::trustDesc(sstring_t descr, int mint)
    : description(descr)
{
    minTrust = mint;
}

inline int trustDesc::getMinTrust(void) const {
    return minTrust;
}

inline const sstring_t& trustDesc::getDescription(void) const {
    return description;
}

inline help_data::help_data(void)
{
    entryMinTrust = 0;
    for(int i = 0 ; i < NCLASS ; ++i)
	minLevel[i] = 0;
}

inline int help_data::descCount(void) const
{
    return descs.size();
}

inline const trustDesc& help_data::getTrustDesc(int index) const
{
    return descs[index];
}

inline int help_data::seeAlsoCount(void) const
{
    return sas.size();
}

inline const sstring_t& help_data::getSeealso(int index) const
{
    return sas[index];
}

inline int help_data::keywordCount(void) const
{
    return kwords.size();
}

inline const sstring_t& help_data::getKeyword(int index) const
{
    return kwords[index];
}


inline int help_data::syntaxCount(void) const
{
    return syntaxes.size();
}

inline const syntaxItem& help_data::getSyntaxItem(int index) const
{
    return syntaxes[index];
}

inline const sstring_t& help_data::getMana(void) const
{
    return mana;
}

inline const sstring_t& help_data::getMove(void) const
{
    return move;
}

inline int help_data::raceCount(void) const
{
    return races.size();
}

inline const sstring_t& help_data::getRace(int index) const
{
    return races[index];
}

inline const sstring_t& help_data::getType(void) const
{
    return type;
}

inline const sstring_t& help_data::getDuration(void) const
{
    return duration;
}

inline const sstring_t& help_data::getDamage(void) const
{
    return damage;
}

inline const sstring_t& help_data::getInst(void) const
{
    return inst;
}

inline uqword help_data::getGcmd(void)
{
    return gcmd;
}

inline int help_data::minTrust(void) const
{
  int _syntax = -1;
  int _desc = -1;

  if( entryMinTrust )
    return entryMinTrust;

  for( int _minTrustSyntax = 0 ;
       _minTrustSyntax < syntaxCount() ;
       _minTrustSyntax++ )
    if( (_syntax == -1) ||
        _syntax > getSyntaxItem(_minTrustSyntax).getMinTrust() )
      _syntax = getSyntaxItem(_minTrustSyntax).getMinTrust();

  for( int _minTrustDesc = 0 ;
       _minTrustDesc < descCount();
       _minTrustDesc++ )
    if( (_desc == -1 ) ||
        _desc > getTrustDesc(_minTrustDesc).getMinTrust() )
      _desc = getTrustDesc(_minTrustDesc).getMinTrust();

  if( syntaxCount() == -1 ) _syntax = MAX_TRUST;
  if( descCount() == -1 ) _desc = MAX_TRUST;

  if( _desc <= _syntax )
    return _desc;
  else
    return _syntax;
}

#define ELEMENT_KEYWORD 0
#define ELEMENT_SYNTAX 1
#define ELEMENT_LEVEL 2
#define ELEMENT_MANA 3
#define ELEMENT_MOVE 4
#define ELEMENT_RACE 5
#define ELEMENT_TYPE 6
#define ELEMENT_DURATION 7
#define ELEMENT_DAMAGE 8
#define ELEMENT_HELPDESC 9
#define ELEMENT_SEEALSO 10
#define ELEMENT_INST 11
#define MAX_ELEMENT_TYPE 12

#endif
