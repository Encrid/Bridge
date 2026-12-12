/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "test_offsets.h"
#include "settings.h"

static void say_title(void)
{
    char text[sizeof(((settings_t *)0)->title)];
    uint32_t len = 0;
    uint32_t i = 0;

    while (i < sizeof(text)) {
        text[i] = (char)acc_get_u8(settings, 0, 0,
            (uint32_t)offsetof(settings_t, title) + i);
        i++;
    }
    while (len < sizeof(text) && text[len])
        len++;
    bridge_log(BRIDGE_LOG_INFO, &(bridge_line_t){ text, len,
        BRIDGE_GET(settings_t, small, settings, 0, 0), 0 });
}

static void say_path(void)
{
    char text[64];
    acc_list_t l = acc_get_list(settings, 0, 0,
        (uint32_t)offsetof(settings_t, path));
    uint32_t len = l.count < sizeof(text) ? l.count : (uint32_t)sizeof(text);

    acc_copy_from_shared(text, l.items, len);
    bridge_log(BRIDGE_LOG_INFO, &(bridge_line_t){ text, len, 0, 0 });
}

static void say_wide(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "flags ratio",
        (uint32_t)BRIDGE_GET(settings_t, flags, settings, 0, 0),
        (uint32_t)BRIDGE_GET(settings_t, ratio, settings, 0, 0));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "big",
        (uint32_t)(BRIDGE_GET(settings_t, big, settings, 0, 0) >> 32), 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "path at",
        BRIDGE_GET(settings_t, path.at, settings, 0, 0), 0);
}

static void say_more(void)
{
#ifdef MORE
    BRIDGE_LOG(BRIDGE_LOG_INFO, "names",
        BRIDGE_GET(settings_t, names[0].len, settings, 0, 0),
        BRIDGE_GET(settings_t, names[1].len, settings, 0, 0));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "levels",
        (uint32_t)(BRIDGE_GET(settings_t, levels[0], settings, 0, 0) + 10),
        (uint32_t)(BRIDGE_GET(settings_t, levels[1], settings, 0, 0) + 10));
#endif
}

BRIDGE_EXPORT(show) int show(void)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "vsync width",
        BRIDGE_GET(settings_t, vsync, settings, 0, 0),
        (uint32_t)BRIDGE_GET(settings_t, width, settings, 0, 0));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "scale mode",
        (uint32_t)(BRIDGE_GET(settings_t, scale, settings, 0, 0) * 100.0f),
        (uint32_t)BRIDGE_GET(settings_t, mode, settings, 0, 0));
    say_title();
    say_path();
    say_wide();
    say_more();
    return (0);
}
