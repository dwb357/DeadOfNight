#include "Flags.h"
#include "Editors.h"

#define EDIT_WIDE	50
#define	EDIT_HIGH	16

class FlagsEditor : public ItemEditor
{
public:
    FlagsEditor(Flags* flags, const char* title);
    
protected:
    
    void		DrawItem(int item, int high);
    void		UseItem(int item);
    void		SelectItem(int /* item */) {};
    
private:
    Flags*		flags;
};


Flags::Flags(const char* n[32])
{
    names = n;
    bits = 0;

    for(max = 31 ; max >= 0 && !n[max] ; --max)
	;
    max++;
}

int Flags::Edit(const char* title)
{
    FlagsEditor		editor(this, title);

    return editor.Edit();
}

void Flags::Describe(char* buf, int len) const
{
    unsigned long	b;
    int			i;
    char*		ptr = buf;
    
    for(i = 0, b = bits ; b && (i < 32) ; ++i, b /= 2)
    {
	if(b & 1)
	{
	    const char*	name = BitName(i);

	    if(ptr != buf)
	    {
		*ptr++ = ' ';
		len--;
	    }
	    
	    while(*name && len > 1)
		*ptr++ = *name++;
	}
    }

    *ptr = 0;
}

const char* Flags::BitName(int num) const
{
    static char	buf[32];
    
    if(names[num] && *names[num])
	return names[num];
    else
    {
	sprintf(buf, "Unnamed %d", num);
	return buf;
    }
}




FlagsEditor::FlagsEditor(Flags* f, const char* t)
: ItemEditor(&f->Bits(), t, f->Max(), EDIT_HIGH, EDIT_WIDE)
{
    flags = f;
}

void FlagsEditor::DrawItem(int item, int high)
{
    MoveToItem(item);
    
    if(high)
	standout();
    
    printw(" %3.3s %s",
	   (flags->Bits() >> item) & 1 ? "on" : "off",
	   flags->BitName(item));
    
    if(high)
	standend();
    
    MoveToItem(item);
}

void FlagsEditor::UseItem(int cmd)
{
    flags->Bits() ^= 1 << cmd;
    SetChanged(1);
}


ostream& operator<<(ostream& str, Flags& f)
{
    return str << f.bits;
}

istream& operator>>(istream& str, Flags& f)
{
    return str >> f.bits;
}

    
