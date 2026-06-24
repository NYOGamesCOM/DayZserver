#include "manager_version.h"

#include <stdio.h>

void manager_version_format(char *buf, size_t buf_size)
{
    if (!buf || buf_size == 0) {
        return;
    }
    snprintf(
        buf,
        buf_size,
        "v%s  %s  built %s %s",
        MANAGER_VERSION_STRING,
        MANAGER_GIT_HASH,
        __DATE__,
        __TIME__);
}

void manager_version_window_title(char *buf, size_t buf_size)
{
    if (!buf || buf_size == 0) {
        return;
    }
    snprintf(
        buf,
        buf_size,
        "DayZ Modded Server Manager v%s (%s)",
        MANAGER_VERSION_STRING,
        MANAGER_GIT_HASH);
}
