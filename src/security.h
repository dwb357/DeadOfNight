#ifndef __SECURITY__
#define __SECURITY__

#include "structs.h"

#define	BAD_PASSWORDS	"badpasswords"

bool track_bad_password(descriptor_data* d, const char* guess);

#endif
