#ifndef __DEFINE_H_BEAST_3D
#define __DEFINE_H_BEAST_3D

#define FALSE                0 
#define TRUE                 1

// Item use timing (WhenUseItem)

#define WUI_NONE              0 // 
#define WUI_NOW               1 // Immediate use: use on the selected target
#define WUI_TARGETOBJ         2 // Select target: use immediately after selection (if a motion is required, use after the motion)
#define WUI_TARGETOBJ2        3 // Select two targets: use when the second is selected (after any required motion)
#define WUI_TARGETINGOBJ      4 // Use directly on the selected target; if none, switch to the target selection cursor (after any required motion)
#define WUI_TARGETOBJPTZ      5 // Select two targets: first an object, then coordinates (after any required motion)
#define WUI_TARGETPTZ         6 // Select target: use immediately after selection (if a motion is required, use after the motion)
#define WUI_TARGETMOVEOBJ     7 // Move to selected object before use
#define WUI_TARGETMOVEPTZ     8 // Move to selected coordinates before use
#define WUI_MENU              9 // Display related menu when using knowledge
#define	WUI_MENU_TOBJ        10 // Open menu, then use on target object
#define WUI_TARGETPTZ_IB     11 // Select coordinates, ignore blocking
#define WUI_TARGETCURSORPTZ  12 // Use coordinates at current mouse cursor immediately

// Activation timing (WhenExcuTe)
#define WET_NONE              0 // 
#define WET_NOW               1 // Immediate activation without timing requirement
#define WET_DEAD              2 // On death
#define WET_ATK               3 // When attacked
#define WET_ATKOTHER          4 // When selected target is attacked
#define WET_BODYSTATE         5 // When body is in a specified state
#define WET_PARRY             6 // After successful evasion
#define WET_ARROW             7 // When attacked by arrows
#define WET_BULLET            8 // When attacked by bullets
#define WET_RANGE             9 // When attacked by arrows or bullets
#define WET_MAGIC            10 // When attacked by direct attack magic
#define WET_HIT              11 // When target attacks

// Activation target (EXecuteTarget)
#define EXT_NONE              0 // 
#define EXT_SELFCHGPARAMET    1 // Modify own parameters
#define EXT_OBJCHGPARAMET     2 // Modify another character's parameters
#define	EXT_MAGICSHOT		  3 // Activates after projectile travels; projectile itself does not inflict damage
#define EXT_MAGICATK          4 // Direct magic attack
#define EXT_AMPLIFICATION     5 // Amplify magic
#define EXT_ATTACKER          6 // Apply to attacked target
#define EXT_MAGIC             7 // Other general magic
#define EXT_ANOTHER           8 // Apply to other people only (unused)
#define EXT_ANOTHERWITH       9 // Apply to another person or self
#define EXT_SUMMON           10 // Summon a living creature
#define EXT_AROUNDATK		 11 // Attack nearby enemies
#define EXT_OTHER            12 // Other effects
#define EXT_TROUPE           13 // Target party
#define EXT_MAGICATKSHOT     14 // Magic attack skill with projectile
#define EXT_MENTALATK		 15 // Mental attack
#define EXT_MELEEATKSHOT     16 // Physical attack skill with projectile
#define EXT_MELEEATK	     17 // Close range melee attack
#define EXT_RANGEATK	     18 // Long range nonmagic attack


// Script executor (WhoExecuteScript)

#define WES_NONE             0 
#define WES_WORLD            1 // Executed by field
#define WES_DEATH            2 // Executed on death
#define WES_DAMAGE           3 // Executed when damage is received
#define WES_EXECUTE          4 // Executed within Execute procedure
#define WES_DIALOG           5 // Executed during dialogue
#define WES_EVENT            6 // Executed by event
#define WES_SCHEDULE_BEGIN   7 // Executed when schedule starts
#define WES_SCHEDULE_END     8 // Executed when schedule ends

// Sex
#define SEX_MALE             0
#define SEX_FEMALE           1
#define SEX_SEXLESS          2

// Object Type

#define OT_OBJ          0 // Background object
#define OT_ANI          1 // Animated object
#define OT_CTRL         2 // Special background object
#define OT_SFX          3 // Special effect object
#define OT_ITEM         4 // Item
#define OT_MOVER        5 // Moving object
#define OT_REGION       6 // Region (event, attribute)
#define OT_SHIP			7 // Airship
#define MAX_OBJTYPE     8

// Object Filter (source)

#define OF_OBJ          0x00000001 // Background object
#define OF_ANI          0x00000002 // Animated background
#define OF_CTRL         0x00000004 // Special background
#define OF_SFX          0x00000008 // Special effect object
#define OF_ITEM         0x00000010
#define OF_MOVER        0x00000020
#define OF_REGION       0x00000040
#define OF_SHIP			0x00000080

// Model Type

#define MODELTYPE_NONE               0
#define MODELTYPE_MESH               1
#define	MODELTYPE_ANIMATED_MESH		 2
#define MODELTYPE_BILLBOARD          3 
#define MODELTYPE_SFX                4 
#define MODELTYPE_ASE				 5		// ASE model

// Model Distant 
#define MD_FAR  0 // Visible from far away: houses, trees, large objects
#define MD_MID  1 //- 
#define MD_NEAR 2 // Prop
#define MD_FIX  3 // Fixed prop, always visible

// Addition Texture
#define ATEX_NONE	0 // Do not use additional mapping
#define ATEX_00		0	// Texture set 00 (default)
#define ATEX_USE	1 // Use additional mapping
#define ATEX_01		1	// Texture set 01
#define ATEX_02		2	// Texture set 02
#define ATEX_03		3	// Texture set 03
#define ATEX_04		4	// Texture set 04
#define ATEX_05		5	// Texture set 05
#define ATEX_06		6	// Texture set 06
#define ATEX_07		7	// Texture set 07
// Item Type

#define ITYPE_ITEM      0
#define ITYPE_CARD      1
#define ITYPE_CUBE      2 
#define ITYPE_PET		3

// Region attribute
#define RA_WORLD         0x00000001
#define RA_DUNGEON       0x00000002
#define RA_NEWBIE        0x00000004
#define RA_BEGIN         0x00000008
#define RA_SAFETY        0x00000010
#define RA_SHRINE        0x00000020
#define RA_FIGHT         0x00000040
#define RA_INN           0x00000080
#define RA_SIGHT         0x00000100
#define RA_DAMAGE        0x00000200
#define RA_TOWN          0x00000400
#define RA_DAYLIGHT      0x00000800
#define RA_PK            0x00001000
#define RA_OX            0x00002000
#define RA_DANGER        0x00004000
#define RA_NO_CHAT       0x00008000
#define RA_NO_ATTACK     0x00010000
#define RA_NO_DAMAGE     0x00020000
#define RA_NO_SKILL      0x00040000
#define RA_NO_ITEM       0x00080000
#define RA_NO_TELEPORT   0x00100000
#ifdef	__SCHOOL0701
#define RA_SCHOOL	0x00200000
#endif	// __SCHOOL0701
#define RA_PENALTY_PK       0x00400000

// Guild Logo
#define CUSTOM_LOGO_MAX		20

#define CITYN_FLARIS        1
#define CITYN_SAINTMORNING  2

#define LANDN_FLARIS        1
#define LANDN_SAINTMORNING  2




// Guide define
#define GUIDE_EVENT_MOVE				0
#define GUIDE_EVENT_KEY_MOVE			1
#define GUIDE_EVENT_KEY_RUN				2
#define GUIDE_EVENT_KEY_JUMP			3
#define GUIDE_EVENT_TRACKING_MOVE		4
#define GUIDE_EVENT_KEY_ZOOM			5
#define GUIDE_EVENT_CAMERAMOVE			6
#define GUIDE_EVENT_KEY_CAMERAMOVE		7
#define GUIDE_EVENT_INTRO				8
#define GUIDE_EVENT_END                 9
#define GUIDE_EVENT_BERSERKERMODE		10
#define GUIDE_FLIGHT					11
#define GUIDE_FLIGHT_METHOD				12

#define APP_SKILL_BEFOREJOB				13
#define APP_SKILL_AFTERJOB				14
#define APP_DEATH_FIELD					15
#define GUIDE_ESSENSE					16
#define GUIDE_CHANGEJOB					17
#define GUIDE_APP_GUILD					18

// AI
#define		MAX_SUMMON		8		// Maximum number of summoned helpers

// Useing attribute
#define UA_ITEM          0x00000001
#define UA_LEVEL         0x00000002
#define UA_QUEST         0x00000004
#define UA_CLASS         0x00000008
#define UA_GENDER        0x00000010
#define UA_TELEPORT      0x00000020
#define UA_QUEST_END     0x00000040

// Trap activation type
#define TOT_RANDOM			0    // Random activation
#define TOT_NOENDU		1    // Activate when durability reaches 0

#endif