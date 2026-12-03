#ifndef __DEFINE_JOB
#define __DEFINE_JOB

#define JTYPE_BASE   0
#define JTYPE_EXPERT 1
#define JTYPE_PRO    2
#define JTYPE_TROUPE 3
#define JTYPE_COMMON 4

#define MAX_JOB_SKILL			3
#define MAX_EXPERT_SKILL		20
#define MAX_PRO_SKILL			20
#define MAX_TROUPE_SKILL		9

#define MAX_JOB_LEVEL			15
#define MAX_EXP_LEVEL			45
#define MAX_PRO_LEVEL			30
#define MAX_TROUPE_LEVEL		1

#define MAX_LEVEL				150

//-------------------------------------------------------
// Do not change job IDs arbitrarily.
// Consult seghope before changing them.
//-------------------------------------------------------
// Job
#define JOB_VAGRANT                 0 
#define MAX_JOBBASE                 1
  
// Expert
#define JOB_MERCENARY               1 // Base jobs
#define JOB_ACROBAT                 2
#define JOB_ASSIST                  3
#define JOB_MAGICIAN                4
#define JOB_PUPPETEER               5
#define MAX_EXPERT                  6

// Professional
#define JOB_KNIGHT      		6
#define JOB_BLADE			7
#define JOB_JESTER		        8
#define JOB_RANGER                   9
#define JOB_RINGMASTER               10
#define JOB_BILLPOSTER               11
#define JOB_PSYCHIKEEPER		12
#define JOB_ELEMENTOR			13
#define JOB_GATEKEEPER               14
#define JOB_DOPPLER                  15
#define MAX_PROFESSIONAL             16
#define MAX_JOB                      16
#define JOB_ALL					MAX_JOB
//-------------------------------------------------------

// SkillGroup    (Disciple)
#define DIS_VAGRANT                 0 //
#define DIS_SWORD                   1 //
#define DIS_DOUBLE                  2 //
#define DIS_CASE                    3 //
#define DIS_JUGGLING                4 //
#define DIS_YOYO                    5 //
#define DIS_RIFLE                   6 //
#define DIS_MARIONETTE              7 //
#define DIS_BOW			    32 // New additions
// Defensive skill group
#define DIS_SHIELD                  8 //
#define DIS_DANCE                   9 //
#define DIS_ACROBATIC              10 //
#define DIS_SUPPORT                23 // Mercenary support skills
// Magic combination skill group
#define DIS_HEAL                   11 //
#define DIS_CHEER                  12 //
#define DIS_ACTING                 13 //
#define DIS_POSTER                 14 //
#define DIS_FIRE                   15 //
#define DIS_WIND                   16 //
#define DIS_WATER                  17 //
#define DIS_EARTH                  18 //
#define DIS_ELECTRICITY            24 //
// Special skills
#define DIS_STRINGDANCE            19 //
#define DIS_GIGAPUPPET             20 //
#define DIS_KNUCKLE                21 //
#define DIS_MAGIC                  22 //

#define DIS_MULTY		23
#define DIS_PSYCHIC		24
#define DIS_CURSE		25
#define DIS_HOLY		26
#define DIS_TWOHANDWEAPON	27
#define DIS_TWOHANDSWORD	28
#define DIS_TWOHANDAXE		29
#define DIS_DOUBLESWORD		30
#define DIS_DOUBLEAXE		31



// Party affiliation
#define TRO_MASTER                  0 // Leader
#define TRO_MEMBERE                 1 // Member

// Guild affiliation
#define GUD_MASTER                  0 // Master
#define GUD_KINGPIN                 1 // Kingpin
#define GUD_CAPTAIN                 2 // Captain
#define GUD_SUPPORTER               3 // Supporter
#define GUD_ROOKIE                  4 // Rookie

// General skill types; not stored in the character.
#endif
/*
#ifndef __DEFINE_JOB
#define __DEFINE_JOB

#define JTYPE_BASE   0
#define JTYPE_EXPERT 1
#define JTYPE_PRO    2

#define MAX_JOB_SKILL    3
#define MAX_EXPERT_SKILL 14

#define MAX_JOB_LEVEL               10
#define MAX_EXP_LEVEL               40
#define MAX_PRO_LEVEL               30

// Job
#define JOB_MERCENARY               0 // Base jobs
#define JOB_ACROBAT                 1
#define JOB_ASSIST                  2
#define JOB_MAGICIAN                3
#define JOB_ENGINEER                4
#define JOB_VAGRANT                 5 // Dummy job
#define MAX_JOBBASE                 5
  
// Expert
#define JOB_GUARD                   5
#define JOB_STRONGMAN               6
#define JOB_MARKMAN                 7
#define JOB_PIERROT                 8
#define JOB_HEALER                  9
#define JOB_BILLPOSTER              10
#define JOB_PYRON                   11
#define JOB_RAINMAKER               12
#define JOB_PUPPETEER               13
#define JOB_GATEKEEPER              14
#define MAX_EXPERT                  15

// Professional
#define JOB_KNIGHT                  16 // Martial artist professional job
#define JOB_BABARIAN                17
#define JOB_DANCER                  18
#define JOB_JESTER                  19 // Performer professional job
#define JOB_STARGAZER               20
#define JOB_ACCOUNTER               21
#define JOB_RAIDEN                  22 // Intercessor professional job
#define JOB_OVERCASTER              23
#define JOB_DOPPLER                 24
#define JOB_STRINGMASTER            25 // Jackbox professional job
#define MAX_PROFESSIONAL            26 
#define MAX_JOB                     26 


// SkillGroup
#define DIS_SWORD                   0 //
#define DIS_AXE                     1 //
#define DIS_MACE                    2 //
#define DIS_TOOL                    3 //
#define DIS_CASE                    4 //
#define DIS_SPEAR                   5 //
#define DIS_WHIP                    6 //
#define DIS_BOW                     7 //
#define DIS_THROWING                8 //
#define DIS_PISTOL                  9 //
#define DIS_RIFLE                  10 //
// Defensive skill group
#define DIS_SHIELD                 11 //
#define DIS_PARRY                  12 //
#define DIS_ACROBAT                13 //

// Magic combination skill group
#define DIS_DIVINEPOWER            14 //
#define DIS_HEAL                   15 //
#define DIS_ASTROLOGY              16 //
#define DIS_FIRE                   17 //
#define DIS_WIND                   18 //
#define DIS_ELECTRICITY            19 //
#define DIS_DARK                   20 //
#define DIS_WATER                  21 //
#define DIS_EARTH                  22 //
// Special skills
#define DIS_CHEER                  23 //
#define DIS_PROPERTIES             24 //
#define DIS_TAMING                 25 //
#define DIS_TALISMANS              26 //
#define DIS_HERCULEAN              27 //
#define DIS_PUPPET                 28 //
#define DIS_MARIONETTE             29 //
#define DIS_STRINGDANCE            30 //

// General skill types; not stored in the character
#endif
*/
