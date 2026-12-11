#ifndef __TOOLS_CONTEXT_H__
#define __TOOLS_CONTEXT_H__

#include <libgorm.h>

#include "../gui/bible-application.h"

static inline GOrmContext* tools_context_get_default (void) {
    return bible_application_get_context (BIBLE_APPLICATION (g_application_get_default ()));
}

#endif
