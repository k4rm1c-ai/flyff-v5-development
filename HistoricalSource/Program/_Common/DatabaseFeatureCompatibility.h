#ifndef DATABASE_FEATURE_COMPATIBILITY_H
#define DATABASE_FEATURE_COMPATIBILITY_H

// The supplied schema has no MAKE_RANKING_STR ranking generator.
// Keep ordinary guilds and existing RANKING_STR read-only rankings.
#undef __H0809_GUILDRANK__

// EVENT_FINAL_STR and LOG_EVENT_STR are absent from the supplied schema.
// Disable the school event and its dependent revisions on every process.
#undef __SCHOOL0701
#undef __SCHOOL0719
#undef __SCHOOL0722
#undef __SCHOOL0802

#endif
