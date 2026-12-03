#ifndef __DEFINE_ITEMKIND
#define __DEFINE_ITEMKIND

// IK_2 distinguishes tab meaning; IK_3 is used in item creation

////////////////////////////////////////////////////////////////////////////
// Primary category
//////////////////////////////////////////////////////////////////////////
#define IK1_GOLD                   0 // Money <-
#define IK1_WEAPON                 1 // Item <-
#define IK1_ARMOR                  2 // Item <-
#define IK1_GENERAL                3 // Item <-
#define IK1_RIDE                   4 // Item <-
#define IK1_SYSTEM                 5 // <-
#define IK1_CHARGED				   6 // Determine whether item is commercial

////////////////////////////////////////////////////////////////////////////
// Secondary category
//////////////////////////////////////////////////////////////////////////
#define IK2_GOLD                   0 // Money <-
#define IK2_WEAPON_HAND            1 // Short range <-
#define IK2_WEAPON_DIRECT          2 // Short range <-
#define IK2_WEAPON_MAGIC           3 // Magic <-
#define IK2_ARMOR                  7 // Armor (suit, shield) <-
#define IK2_ARMORETC               8 // Auxiliary armor (gauntlets, etc.) <-
#define IK2_CLOTH                  9 // Costumes (general clothing) <-
#define IK2_CLOTHETC              10 // Auxiliary costumes (gauntlets, etc.) <-
#define IK2_REFRESHER             11 // Perfume form <-
#define IK2_POTION                12 // Bottle form <-
#define IK2_JEWELRY               13 // Accessories <-
#define IK2_FOOD                  14 // Food <-
#define IK2_MAGIC                 15 // Magic items <-
#define IK2_GEM                   16 // Gems <-
#define IK2_MATERIAL              17 // Crafting materials <-
#define IK2_TOOLS                 18 // Tools <-
#define IK2_SYSTEM                19 // System use <-
#define IK2_RIDING                20 // Small flying vehicle <-
#define IK2_MOB                   21 // Items used by monsters
#define IK2_BLINKWING             22 //<-
#define IK2_AIRFUEL               23 // Flying vehicle fuels <-
#define IK2_CHARM                 24 // Poster
#define IK2_BULLET                25 // Projectile
#define IK2_TEXT                  26 // Document
#define IK2_GMTEXT				  27 // GM command
#define IK2_GENERAL				  28 // General item category when no other category applies
#define	IK2_BUFF					29	// Buff item

////////////////////////////////////////////////////////////////////////////
// Tertiary category
//////////////////////////////////////////////////////////////////////////
#define IK3_GOLD                   0 //<-
// Weapon related (IK_WEAPON)
#define IK3_HAND                   1 //<-
#define IK3_SWD                    2 //<-
#define IK3_AXE                    3 //<-
#define IK3_CHEERSTICK             4 // <-
#define IK3_KNUCKLEHAMMER          5 //<-
#define IK3_WAND                   6 //<-
#define IK3_STAFF                  7 //<-
#define IK3_THSWD                  8 // Two-handed sword
#define IK3_THAXE                  9 // Two-handed axe
#define IK3_VIRTUAL               10 // Virtual item used by monsters
#define IK3_YOYO                  11 // Yoyo
#define IK3_BOW                   12 // Bow
#define IK3_YOBO				  13 // Use yoyo and bow together

// Armor related (IK_ARMOR)
#define IK3_SHIELD                16 // Shield <-
#define IK3_HELMET                17 // Head protection armor <-
#define IK3_SUIT                  18 // Torso protection armor <-
#define IK3_GAUNTLET              19 // Hand protection armor <-
#define IK3_BOOTS                 20 // Foot protection armor <-

// Costume related (IK2_CLOTH)
#define IK3_HAT                   21 // Costume hat <-
#define IK3_MASK                  22 // Costume shoes <-
#define IK3_SHOES                 23 // Costume shoes <-
#define IK3_CLOAK                 24 // Costume cloak <-
#define IK3_CLOTH                 57 // Clothing
#define IK3_GLOVE                 58 // Gloves

// General items
#define IK3_REFRESHER             25 // Mental power recovery <-
#define IK3_POTION                26 // Various bottles <-
#define IK3_EARRING               27 // Earrings <-
#define IK3_NECKLACE              28 // Necklaces <-
#define IK3_RING                  29 // Rings <-
#define IK3_INSTANT               30 // Ready-to-eat food <-
#define IK3_COOKING               31 // Cooked food <-
#define IK3_ICECEARM              32 // Prepared ice cream 2 <-
#define IK3_PILL                  59 // Nutritional supplement pill
#define IK3_MAGICTRICK            33 // Various magic supplies <-
#define IK3_GEM                   34 // Ordinary gem <-
#define IK3_DRINK                 35 // Vitality recovery <-
#define IK3_COLLECTER		      36 // Collector <-
#define IK3_ELECARD		          37 // Element card <-
#define IK3_DICE		          38 // Power dice <-
#define IK3_SUPSTONE		      39 // Auxiliary stone <-
 
// Mount
#define IK3_BOARD                 40 // Board-type mount (hands usable) <-
#define IK3_STICK                 41 // Ride-on mount (hands unavailable) <-
#define IK3_EVENTMAIN             42 // Event item: automatic award, cannot sell, trade or pick up
#define IK3_QUEST                 43 // Quest item <-
#define IK3_MAP                   44 // Quest item <-
#define IK3_BLINKWING             45 // Quest item <-
#define IK3_EVENTSUB              46 // Event item: automatic award, otherwise normal item behavior
#define IK3_TOWNBLINKWING         47 // Blinkwing returning only to town

// Flying vehicle item 2
#define IK3_ACCEL		          48 // Acceleration fuel item <-
#define IK3_DELETE		          49 // When dwItemkind3 is set to this, automatically delete when character loads

// Commercial items
#define IK3_SCROLL		          50 //<-
#define IK3_ENCHANTWEAPON	      51
#define IK3_CFLIGHT		          52
#define IK3_BFLIGHT		          53
#define IK3_MAGICBOTH		      54
#define IK3_KEY				      55
#define IK3_BCHARM		          55
#define IK3_RCHARM		          56 
#define IK3_ARROW		          60

// Socket cards and piercing dice
#define IK3_PIERDICE			  61
#define IK3_SOCKETCARD			  62
#define IK3_SOCKETCARD2 63

// Document category
#define IK3_TEXT_BOOK             70 // Document
#define IK3_TEXT_SCROLL	          71 // Document
#define IK3_TEXT_LETTER           72 // Document

// Administrator commands as items
#define	IK3_TEXT_UNDYING		  80
#define	IK3_TEXT_DISGUISE		  81
#define IK3_TEXT_INVISIBLE		  82
#define IK3_TEXT_GM				  83

// BINDS
#define	IK3_BINDS		84
// PET
#define IK3_PET					100		// Pet summoning items

#define MAX_ITEM_KIND3           119 // Total ItemKind3 count
#define MAX_UNIQUE_SIZE	         400

// Control object kind
#define CK1_CHEST				0    // Treasure chest
#define CK1_DOOR				1    // Door
#define CK1_TRIGGER				2    // Motion object

#define CK2_FADE				1    // Disappearing control
#define CK2_KEEP				2    // Persistent control

#define CK3_FULL				1    // Full animation
#define CK3_HALF				2    // Half animation





#endif