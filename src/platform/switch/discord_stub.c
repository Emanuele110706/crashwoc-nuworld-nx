/* No Discord on the Switch: the rich presence calls main.c makes do nothing. */
#include "platform/discord.h"

bool nw_discord_start(const NwDiscordConfig *config)
{
    (void)config;
    return false;
}

void nw_discord_enable(bool on)
{
    (void)on;
}

void nw_discord_set(const NwActivity *activity)
{
    (void)activity;
}

void nw_discord_stop(void)
{
}

bool nw_discord_ready(void)
{
    return false;
}
