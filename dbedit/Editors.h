#ifndef EDITORS_H
#define	EDITORS_H

#ifndef EDIT_H
#include "edit.h"
#endif
#include <linux/termios.h>
#ifndef _CursesWindow_h
#include "CursesW.h"
#endif

class Editor : public CursesWindow
{
public:
    Editor(const char* title, int lines, int cols);
    Editor(void);
    virtual		~Editor(void);

    int			Edit(void);

    virtual void	SetChanged(int iChanged);
    virtual int		Changed(void)		{ return changed; }

    virtual int		DoCommand(int cmd) = 0;

    virtual void	DrawString(const char* ptr,
				   int line, int col,
				   int lines, int cols);
    
protected:
    virtual void	Redraw(int force);
    virtual void	DrawFrame(void);
    virtual void	DrawItems(void) = 0;
    virtual void	Save(void) = 0;
    virtual void	Undo(void) = 0;
    
    const char*		title;
    int			width;

private:
    int			changed : 1;
};


class ItemEditor : public Editor
{
public:
    ItemEditor(unsigned long* value, const char* title, int items,
	       int lines, int cols, int startPt = 0, int colCnt = 2);
    
    virtual void	DrawItems(void);
    
    virtual int		DoCommand(int cmd);

    virtual void	MoveToItem(int cmd);

    virtual int		Items(void) const
    {
	return items;
    }
    virtual int		Items(int i);
    
protected:
    virtual void	SelectItem(int item) = 0;
    virtual void	UseItem(int item) = 0;
    virtual void	DrawItem(int item, int high) = 0;

    virtual void	Save(void);
    virtual void	Undo(void);
    
    unsigned long*	value;
    unsigned long	startValue;
    int			curItem;
    int			items;
    int			colCount;
};


class StringEditor : public Editor
{
public:
    StringEditor(char** value, const char* title, int lines, int cols);
    StringEditor(const char* title, int lines, int cols);
    ~StringEditor(void);
    
    virtual void	DrawFrame(void);
    virtual void	DrawItems(void);
    virtual int		DoCommand(int cmd);

    virtual void	SetString(const char* string);
    
protected:
    void		MakeBuffer(void);
    void		KillBuffer(void);
    void		ReplaceSoftCR(void);
    void		WordWrap(void);
    void		InsertChar(char ch);
    void		OverwriteChar(char ch);
    void		DeleteChar(int before);
    void		DeleteLine(void);
    void		ToggleInsert(void);
    void		DrawInsert(void);
    void		RawInsert(char* point, char ch);
    void		SetInsert(int ins)		{ insert = ins; }
    char*		FindPoint(int line, int col);

    virtual void	Save(void);
    virtual void	Undo(void);
    
protected:
    char*		buffer;
    int			length;

private:
    char**		value;

    int			cols;
    int			lines;

    char*		point;
    int			line;
    int			col;
    
    int			insert : 1;
};

class NumberEditor : public StringEditor
{
public:
    NumberEditor(long* value, const char* title);
    ~NumberEditor(void);

private:
    long*		value;
};

class DoubleEditor : public StringEditor
{
public:
    DoubleEditor(double* value, const char* title);
    ~DoubleEditor(void);

private:
    double*		value;
};

#endif
