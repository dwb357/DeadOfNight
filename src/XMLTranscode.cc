#include "XMLTranscode.h"
#include <stdio.h>

XMLTranscode::XMLTranscode(int value)
{
    char	buf[32];
    snprintf(buf, sizeof(buf), "%d", value);

    cstr = XMLString::replicate(buf);
}
