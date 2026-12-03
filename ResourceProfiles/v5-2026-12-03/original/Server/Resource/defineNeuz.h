#ifndef __DEFINE_NEUZ
#define __DEFINE_NEUZ

#define AII_NONE			0
#define AII_MOVER			1
#define AII_MONSTER			2
#define AII_HUMAN			3
#define	AII_CLOCKWORKS		4
#define AII_PET				5

// Group settings
#define GRP_ALL               0
#define GRP_SOLO              1
#define GRP_PARTY             2
#define GRP_GUILD             3

#define	PARTS_HEAD				0  // Excluded from equipment
#define	PARTS_HAIR				1  // Excluded from equipment
#define	PARTS_UPPER_BODY		2
#define	PARTS_LOWER_BODY		3
#define	PARTS_HAND				4
#define	PARTS_FOOT				5
#define	PARTS_CAP				6
#define	PARTS_ROBE				7
#define	PARTS_CLOAK				8
#define	PARTS_LWEAPON			9 
#define	PARTS_RWEAPON			10
#define	PARTS_SHIELD  			11
#define	PARTS_MASK              12
#define	PARTS_RIDE              13 // Excluded from equipment; should be after 16, but retained here to avoid conversion
// End of simultaneously displayed parts
// Consult xuzhu before increasing beyond 16; otherwise errors occur
#define	PARTS_CAP2              14 // Excluded from equipment
#define	PARTS_UPPER2            15 // Excluded from equipment

// Parts not rendered on screen use IDs 16 and above, such as earrings and rings
#define	PARTS_LOWER2            16
#define	PARTS_HAND2             17
#define	PARTS_FOOT2             18
// Equipped parts up to here hide other parts (different from exclusive)
#define	PARTS_NECKLACE1         19 // Necklace
#define	PARTS_RING1             20 // Ring
#define	PARTS_RING2             21
#define	PARTS_EARRING1          22 // Earring
#define	PARTS_EARRING2          23
#define	PARTS_PROPERTY          24 // Space for accessories other than necklaces, rings and earrings
#define	PARTS_BULLET            25 // Slots for various projectiles

#ifdef __YPARTS_EX

#define	PARTS_HAT				26 // Fashion hat
#define	PARTS_CLOTH				27 // Fashion suit
#define	PARTS_GLOVE				28 // Fashion gloves
#define	PARTS_BOOTS				29 // Fashion boots
#define	PARTS_CLOAK2			30 // Fashion cloak
#define	MAX_HUMAN_PARTS         31

#else //__YPARTS_EX

// Equipped parts up to here are completely separate from model rendering
#define	MAX_HUMAN_PARTS         26

#endif //__YPARTS_EX

/*
#define	PARTS_NECKLACE1         12 // Necklace
#define	PARTS_RING1             13 // Ring
#define	PARTS_RING2             14
#define	PARTS_EARRING1          15 // Earring
#define	PARTS_EARRING2          16
#define	PARTS_PROPERTY          17 // Space for accessories other than necklaces, rings and earrings
*/

// Structure Type
#define SRT_NONE                 0 
#define SRT_LODESTAR             1 
#define SRT_LODELOGHT            2 
#define SRT_STATION              3
#define SRT_WEAPON               4
#define SRT_SHIELD               5
#define SRT_FOOD                 6
#define SRT_MAGIC                7
#define SRT_GENERAL              8 
#define SRT_PUBLICOFFICE         9 
#define SRT_QUESTOFFICE         10 
#define SRT_DUNGEON             11
#define SRT_BUCKLER				12
#define SRT_WARPZONE			13
#define MAX_STRUCTURE            20


// Quest state
#define QS_BEGIN                0
#define QS_END                  14


//#define	PARTS_PONYTAIL 			7


// Warning: add corresponding text when adding entries here
// Update defineText.h and texClient.txt for text
// The order in defineText.h must match MMI
#define MMI_DIALOG			0 // Talk
#define MMI_QUEST			1 // Quest
#define MMI_TRADE			2 // Trade
#define MMI_FIGHT			3 // Duel
#define MMI_MESSAGE			4 // Message
#define MMI_ADD_MESSENGER	5 // Add messenger contact
#define MMI_INVITE_PARTY    6 // Join party
#define MMI_INVITE_COMPANY  7 // Join party
#define MMI_MARKING			8 // Mark location
#define MMI_BANKING			9 // Bank
#define MMI_DUEL			10	// Duel request
#define MMI_DUEL_PARTY		11 // Party duel
#define MMI_TRACE			12 // Private trade
#define MMI_BEAUTYSHOP		13 // Beauty shop
#define MMI_REPAIR  		14 // Repair window
#define MMI_GUILDBANKING	15 // Guild warehouse
#define MMI_RANK_GUILD		16 // Guild ranking
#define MMI_RANK_WAR		17 // Guild war win/loss ranking
#define MMI_RANK_INFO		18 // Other guild ranking
#define MMI_UPGRADE			19 // Refining window
#define MMI_CHANGEELEM          20 // Change element
#define MMI_INPUT_REWARD        21 // Place bounty
#define MMI_SHOW_REWARD		22 // View bounty
#define MMI_PIERCING		23
#define MMI_QUERYEQUIP		24
#define MMI_POST			25
#define MMI_GUILDWAR_APP			26
#define MMI_GUILDWAR_STATE			27
#define MMI_GUILDWAR_CANCEL			28
#define MMI_GUILDWAR_JOIN			29
#define MMI_GUILDCOMBAT_RANKING		30 
#define MMI_CHEER			31 

#define MAX_MOVER_MENU		32 // Increase this value when adding MMI entries

#define MGI_APPELL_UP		0	// Increase title
#define MGI_APPELL_DOWN		1
#define MGI_CLASS_UP		2	// Increase rank
#define MGI_CLASS_DOWN		3
#define MGI_GUILD_LEAVE		4	// Withdraw
#define MGI_NICKNAME		5	// Assign nickname

#define MGI_GUILD_MENU		6

// Motion and action
#define MOT_BASE_NONE            0
#define MOT_BASE_BATTLE          1
#define MOT_BASE_SIT             2
#define MOT_BASE_PICKUP          3
#define MOT_BASE_HANDSHAKE       4
#define MOT_BASE_AMBIGUOUS       5
#define MOT_BASE_YES             6
#define MOT_BASE_NO              7
#define MOT_BASE_SPRINT          8
#define MOT_BASE_PARADEREST      9
#define MOT_BASE_ATTENTION      10
#define MOT_BASE_SCISSORS       11
#define MOT_BASE_ROCK           12
#define MOT_BASE_PAPER          13
#define MOT_BASE_POINTWAYNORTH  14
#define MOT_BASE_POINTWAYSOUTH  15
#define MOT_BASE_POINTWAYEAST   16
#define MOT_BASE_POINTWAYWEST   17
#define MOT_BASE_KNEEDOWN       18
#define MOT_BASE_PUSHUP         19
#define MOT_BASE_HIPKIDDING     20
#define MOT_BASE_JAB            21
#define MOT_BASE_HEAD           22
#define MOT_BASE_RISESWORD      23
#define MOT_BASE_COLLECT        24
#define MOT_BASE_ESCAPE         25
#define MOT_BASE_CHEER          26
#define MOT_BASE_AUTOATTACK     27


/*
// Action sequence
#define		SEQ_STOP			0 MTI_STAND
#define		SEQ_WALK			1 MTI_WALK
#define		SEQ_ASTOP			2 MTI_STANDFIGHT
#define		SEQ_AWALK			3 MTI_WALKFIGHT
#define		SEQ_RUN				4
#define		SEQ_DEFENSE			6	
#define		SEQ_DAMAGE			7
#define		SEQ_DIE				8
#define		SEQ_BACKWARD		9
#define		SEQ_JUMP			10
#define		SEQ_FJUMP			11
#define		SEQ_JUMPREADY		12
#define		SEQ_LAND			13

#define		SEQ_ATTACK1 		20
#define		SEQ_ATTACK2			21

#define		SEQ_FSTAND			32
#define		SEQ_FRTURN			34
#define		SEQ_FLTURN			35

#define     SEQ_WALK_BACK_FIGHT  3 
#define     SEQ_WALK_BACK        9
*/

// Base

// Motion index

// General motion
#define	MTI_STAND               0
#define	MTI_IDLE1               1
#define	MTI_IDLE2               2 
#define	MTI_WALK                3
#define MTI_BACK                4
#define	MTI_RUN                 5
#define	MTI_DMG1                6
#define	MTI_DMG2                7
#define	MTI_DIE1                8  
#define	MTI_DMGLIVE             9 
#define	MTI_DMGDIE              10 
#define	MTI_DMGFLY              11
#define	MTI_GROGGY              12
#define	MTI_JUMP1               13
#define	MTI_JUMP2               14
#define	MTI_JUMP3               15
#define	MTI_JUMP4               16
#define	MTI_IN				    17
#define	MTI_OUT				    18
#define	MTI_SWIM                19
#define	MTI_SIT                 20
#define	MTI_SITSTAND            21
#define	MTI_GETUP               22
#define	MTI_ATK1                23
#define	MTI_ATK2                24
#define	MTI_ATK3                25
#define	MTI_ATK4                26
#define	MTI_ATK5                27
#define	MTI_ATK6                28
#define	MTI_ATK7                29
#define	MTI_ATK8                30

#define	MTI_FSTAND1_A           31 
#define	MTI_FIDLE1_A            32 //
#define	MTI_FIDLE2_A            33 //
#define	MTI_FLTURN1_A           34
#define	MTI_FLTURN2_A           35 //
#define	MTI_FRTURN1_A           36 
#define	MTI_FRTURN2_A           37 // 
#define	MTI_FRUNNING1_A         38 //  
#define	MTI_FRUNNING2_A         39 /// 
#define MTI_FDMG1_A             40
#define MTI_FATK1_A             41
#define MTI_FATK2_A             42
#define MTI_FATK3_A             43

#define	MTI_FSTAND1_B           61 
#define	MTI_FIDLE1_B            62 //
#define	MTI_FIDLE2_B            63 //
#define	MTI_FLTURN1_B           64
#define	MTI_FLTURN2_B           65 //
#define	MTI_FRTURN1_B           66 
#define	MTI_FRTURN2_B           67 // 
#define	MTI_FRUNNING1_B         68 //  
#define	MTI_FRUNNING2_B         69 /// 
#define MTI_FDMG1_B             70
#define MTI_FATK1_B             71
#define MTI_FATK2_B             72
#define MTI_FATK3_B             73

#define	MTI_FSTAND1_C           91 
#define	MTI_FIDLE1_C            92 //
#define	MTI_FIDLE2_C            93 //
#define	MTI_FLTURN1_C           94
#define	MTI_FLTURN2_C           95 //
#define	MTI_FRTURN1_C           96 
#define	MTI_FRTURN2_C           97 // 
#define	MTI_FRUNNING1_C         98 //  
#define	MTI_FRUNNING2_C         99 /// 
#define MTI_FDMG1_C            100
#define MTI_FATK1_C            101
#define MTI_FATK2_C            102
#define MTI_FATK3_C            103

#define MTI_PICKUP             121 // Motion indices are now stored; IDs cannot change and there is no room to insert above - xuzhu
#define MTI_HANDSHAKE          122
#define MTI_AMBIGUOUS          123
#define MTI_YES                124
#define MTI_NO                 125
#define MTI_SPRINT             126
#define MTI_PARADEREST         127
#define MTI_ATTENTION          128
#define MTI_SCISSORS           129
#define MTI_ROCK               130
#define MTI_PAPER              131
#define MTI_POINTWAYNORTH      132
#define MTI_POINTWAYSOUTH      133
#define MTI_POINTWAYEAST       134
#define MTI_POINTWAYWEST       135
#define MTI_KNEEDOWN           136
#define MTI_PUSHUP             137
#define MTI_HIPKIDDING         138
#define MTI_JAB                139
#define MTI_HEAD               140
#define MTI_RISESWORD          141
#define MTI_COLLECT			   142 // Gathering motion
#define MTI_APPEAR			   143 // Appearance motion
#define MTI_APPEAR2			   144 // Appearance motion 2
#define MTI_CHEERSAME		   145 // Same-sex cheer motion
#define MTI_CHEEROTHER		   146 // Opposite-sex cheer motion
  


#define	MTI_LOGOUT             194
#define	MTI_ACCLAIM            195
#define	MTI_CLAPDOWN           196
#define	MTI_CLAPUP             197
#define	MTI_LEVELUP            198
#define	MTI_STAND2             199 // Separate entry so ponytail appears behind character on character selection screen
#define MTI_FLYWALK	       231 // Psykeeper and Elementor movement
#define MTI_FLYBACK	       232 // Psykeeper and Elementor movement
#define MTI_FLYRUN	       233 // Psykeeper and Elementor movement

// Sworld combat mode motion
#define	MTI_STAND_01           200
#define	MTI_IDLE1_01           201
#define	MTI_IDLE2_01           202
#define	MTI_WALK_01            203
#define MTI_BACK_01            204
#define	MTI_RUN_01             205
#define	MTI_DMG1_01            206
#define	MTI_DMG2_01            207
#define	MTI_DIE1_01            208
#define	MTI_DMGLIVE_01         209
#define	MTI_DMGDIE_01          210 
#define	MTI_DMGFLY_01          211
#define	MTI_GROGGY_01          212
#define	MTI_JUMP1_01           213
#define	MTI_JUMP2_01           214
#define	MTI_JUMP3_01           215
#define	MTI_JUMP4_01           216
#define	MTI_IN_01              217
#define	MTI_OUT_01             218
#define	MTI_SWIM_01            219
#define	MTI_SIT_01             220
#define	MTI_SITSTAND_01        221
#define	MTI_GETUP_01           222
#define	MTI_ATK1_01            223
#define	MTI_ATK2_01            224
#define	MTI_ATK3_01            225
#define	MTI_ATK4_01            226
#define	MTI_ATK5_01            227
#define	MTI_ATK6_01            228
#define	MTI_ATK7_01            229
#define	MTI_ATK8_01            230 

//#define	MTI_ATK8_01            230 

// Wand combat mode motion
#define	MTI_STAND_02           300
#define	MTI_IDLE1_02           301
#define	MTI_IDLE2_02           302
#define	MTI_WALK_02            303
#define	MTI_BACK_02            304
#define	MTI_RUN_02             305
#define	MTI_DMG1_02            306
#define	MTI_DMG2_02            307
#define	MTI_DIE1_02            308
#define	MTI_DMGLIVE_02         309
#define	MTI_DMGDIE_02          310
#define	MTI_DMGFLY_02          311
#define	MTI_GROGGY_02          312
#define	MTI_JUMP1_02           313
#define	MTI_JUMP2_02           314
#define	MTI_JUMP3_02           315
#define	MTI_JUMP4_02           316
#define	MTI_IN_02              317
#define	MTI_OUT_02             318
#define	MTI_SWIM_02            319
#define	MTI_SIT_02             320
#define	MTI_SITSTAND_02        321
#define	MTI_GETUP_02           322
#define	MTI_ATK1_02            323
#define	MTI_ATK2_02            324
#define	MTI_ATK3_02            325
#define	MTI_ATK4_02            326
#define	MTI_ATK5_02            327
#define	MTI_ATK6_02            328
#define	MTI_ATK7_02            329
#define	MTI_ATK8_02            330

// Cheer baton combat mode motion
#define	MTI_STAND_03           400
#define	MTI_IDLE1_03           401
#define	MTI_IDLE2_03           402
#define	MTI_WALK_03            403
#define	MTI_BACK_03            404
#define	MTI_RUN_03             405
#define	MTI_DMG1_03            406
#define	MTI_DMG2_03            407
#define	MTI_DIE1_03            408
#define	MTI_DMGLIVE_03         409
#define	MTI_DMGDIE_03          410
#define	MTI_DMGFLY_03          411
#define	MTI_GROGGY_03          412
#define	MTI_JUMP1_03           413
#define	MTI_JUMP2_03           414
#define	MTI_JUMP3_03           415
#define	MTI_JUMP4_03           416
#define	MTI_IN_03			   417
#define	MTI_OUT_03			   418
#define	MTI_SWIM_03            419
#define	MTI_SIT_03             420
#define	MTI_SITSTAND_03        421
#define	MTI_GETUP_03           422
#define	MTI_ATK1_03            423
#define	MTI_ATK2_03            424
#define	MTI_ATK3_03            425
#define	MTI_ATK4_03            426
#define	MTI_ATK5_03            427
#define	MTI_ATK6_03            428
#define	MTI_ATK7_03            429
#define	MTI_ATK8_03            430

// Axe combat mode motion
#define	MTI_STAND_04           500
#define	MTI_IDLE1_04           501
#define	MTI_IDLE2_04           502
#define	MTI_WALK_04            503
#define	MTI_BACK_04            504
#define	MTI_RUN_04             505
#define	MTI_DMG1_04            506
#define	MTI_DMG2_04            507
#define	MTI_DIE1_04            508
#define	MTI_DMGLIVE_04         509
#define	MTI_DMGDIE_04          510
#define	MTI_DMGFLY_04          511
#define	MTI_GROGGY_04          512
#define	MTI_JUMP1_04           513
#define	MTI_JUMP2_04           514
#define	MTI_JUMP3_04           515
#define	MTI_JUMP4_04           516
#define	MTI_IN_04			   517
#define	MTI_OUT_04			   518
#define	MTI_SWIM_04            519
#define	MTI_SIT_04             520
#define	MTI_SITSTAND_04        521
#define	MTI_GETUP_04           522
#define	MTI_ATK1_04            523
#define	MTI_ATK2_04            524
#define	MTI_ATK3_04            525
#define	MTI_ATK4_04            526
#define	MTI_ATK5_04            527
#define	MTI_ATK6_04            528
#define	MTI_ATK7_04            529
#define	MTI_ATK8_04            530

// Staff combat mode motion
#define	MTI_STAND_05           600
#define	MTI_IDLE1_05           601
#define	MTI_IDLE2_05           602
#define	MTI_WALK_05            603
#define	MTI_BACK_05            604
#define	MTI_RUN_05             605
#define	MTI_DMG1_05            606
#define	MTI_DMG2_05            607
#define	MTI_DIE1_05            608
#define	MTI_DMGLIVE_05         609
#define	MTI_DMGDIE_05          610
#define	MTI_DMGFLY_05          611
#define	MTI_GROGGY_05          612
#define	MTI_JUMP1_05           613
#define	MTI_JUMP2_05           614
#define	MTI_JUMP3_05           615
#define	MTI_JUMP4_05           616
#define	MTI_IN_05			   617
#define	MTI_OUT_05			   618
#define	MTI_SWIM_05            619
#define	MTI_SIT_05             620
#define	MTI_SITSTAND_05        621
#define	MTI_GETUP_05           622
#define	MTI_ATK1_05            623
#define	MTI_ATK2_05            624
#define	MTI_ATK3_05            625
#define	MTI_ATK4_05            626
#define	MTI_ATK5_05            627
#define	MTI_ATK6_05            628
#define	MTI_ATK7_05            629
#define	MTI_ATK8_05            630

// Knuckle hammer combat mode motion
#define	MTI_STAND_06           700
#define	MTI_IDLE1_06           701
#define	MTI_IDLE2_06           702
#define	MTI_WALK_06            703
#define	MTI_BACK_06            704
#define	MTI_RUN_06             705
#define	MTI_DMG1_06            706
#define	MTI_DMG2_06            707
#define	MTI_DIE1_06            708
#define	MTI_DMGLIVE_06         709
#define	MTI_DMGDIE_06          710
#define	MTI_DMGFLY_06          711
#define	MTI_GROGGY_06          712
#define	MTI_JUMP1_06           713
#define	MTI_JUMP2_06           714
#define	MTI_JUMP3_06           715
#define	MTI_JUMP4_06           716
#define	MTI_IN_06			   717
#define	MTI_OUT_06			   718
#define	MTI_SWIM_06            719
#define	MTI_SIT_06             720
#define	MTI_SITSTAND_06        721
#define	MTI_GETUP_06           722
#define	MTI_ATK1_06            723
#define	MTI_ATK2_06            724
#define	MTI_ATK3_06            725
#define	MTI_ATK4_06            726
#define	MTI_ATK5_06            727
#define	MTI_ATK6_06            728
#define	MTI_ATK7_06            729
#define	MTI_ATK8_06            730

// Two-handed sword and axe combat motion
#define	MTI_STAND_07           800
#define	MTI_IDLE1_07           801
#define	MTI_IDLE2_07           802
#define	MTI_WALK_07            803
#define	MTI_BACK_07            804
#define	MTI_RUN_07             805
#define	MTI_DMG1_07            806
#define	MTI_DMG2_07            807
#define	MTI_DIE1_07            808
#define	MTI_DMGLIVE_07         809
#define	MTI_DMGDIE_07          810
#define	MTI_DMGFLY_07          811
#define	MTI_GROGGY_07          812
#define	MTI_JUMP1_07           813
#define	MTI_JUMP2_07           814
#define	MTI_JUMP3_07           815
#define	MTI_JUMP4_07           816
#define	MTI_IN_07			   817
#define	MTI_OUT_07			   818
#define	MTI_SWIM_07            819
#define	MTI_SIT_07             820
#define	MTI_SITSTAND_07        821
#define	MTI_GETUP_07           822
#define	MTI_ATK1_07            823
#define	MTI_ATK2_07            824
#define	MTI_ATK3_07            825
#define	MTI_ATK4_07            826
#define	MTI_ATK5_07            827
#define	MTI_ATK6_07            828
#define	MTI_ATK7_07            829
#define	MTI_ATK8_07            830

// Dual wield combat motion
#define	MTI_STAND_08           900
#define	MTI_IDLE1_08           901
#define	MTI_IDLE2_08           902
#define	MTI_WALK_08            903
#define	MTI_BACK_08            904
#define	MTI_RUN_08             905
#define	MTI_DMG1_08            906
#define	MTI_DMG2_08            907
#define	MTI_DIE1_08            908
#define	MTI_DMGLIVE_08         909
#define	MTI_DMGDIE_08          910
#define	MTI_DMGFLY_08          911
#define	MTI_GROGGY_08          912
#define	MTI_JUMP1_08           913
#define	MTI_JUMP2_08           914
#define	MTI_JUMP3_08           915
#define	MTI_JUMP4_08           916
#define	MTI_IN_08			   917
#define	MTI_OUT_08			   918
#define	MTI_SWIM_08            919
#define	MTI_SIT_08             920
#define	MTI_SITSTAND_08        921
#define	MTI_GETUP_08           922
#define	MTI_ATK1_08            923
#define	MTI_ATK2_08            924
#define	MTI_ATK3_08            925
#define	MTI_ATK4_08            926
#define	MTI_ATK5_08            927
#define	MTI_ATK6_08            928
#define	MTI_ATK7_08            929
#define	MTI_ATK8_08            930

// Ringmaster stick combat motion
#define	MTI_STAND_09           2000
#define	MTI_IDLE1_09           2001
#define	MTI_IDLE2_09           2002
#define	MTI_WALK_09            2003
#define	MTI_BACK_09            2004
#define	MTI_RUN_09             2005
#define	MTI_DMG1_09            2006
#define	MTI_DMG2_09            2007
#define	MTI_DIE1_09            2008
#define	MTI_DMGLIVE_09         2009
#define	MTI_DMGDIE_09          2010
#define	MTI_DMGFLY_09          2011
#define	MTI_GROGGY_09          2012
#define	MTI_JUMP1_09           2013
#define	MTI_JUMP2_09           2014
#define	MTI_JUMP3_09           2015
#define	MTI_JUMP4_09           2016
#define	MTI_IN_09	       2017
#define	MTI_OUT_09	       2018
#define	MTI_SWIM_09            2019
#define	MTI_SIT_09             2020
#define	MTI_SITSTAND_09        2021
#define	MTI_GETUP_09           2022
#define	MTI_ATK1_09            2023
#define	MTI_ATK2_09            2024
#define	MTI_ATK3_09            2025
#define	MTI_ATK5_09            2026
#define	MTI_ATK6_09            2027
#define	MTI_ATK7_09            2028
#define	MTI_ATK8_09            2029

// Billposter knuckle combat motion
#define	MTI_STAND_10           2100
#define	MTI_IDLE1_10           2101
#define	MTI_IDLE2_10           2102
#define	MTI_WALK_10            2103
#define	MTI_BACK_10            2104
#define	MTI_RUN_10             2105
#define	MTI_DMG1_10            2106
#define	MTI_DMG2_10            2107
#define	MTI_DIE1_10            2108
#define	MTI_DMGLIVE_10         2109
#define	MTI_DMGDIE_10          2110
#define	MTI_DMGFLY_10          2111
#define	MTI_GROGGY_10          2112
#define	MTI_JUMP1_10           2113
#define	MTI_JUMP2_10           2114
#define	MTI_JUMP3_10           2115
#define	MTI_JUMP4_10           2116
#define	MTI_IN_10	       2117
#define	MTI_OUT_10	       2118
#define	MTI_SWIM_10            2119
#define	MTI_SIT_10             2120
#define	MTI_SITSTAND_10        2121
#define	MTI_GETUP_10           2122
#define	MTI_ATK1_10            2123
#define	MTI_ATK2_10            2124
#define	MTI_ATK3_10            2125
#define	MTI_ATK4_10            2126
#define	MTI_ATK5_10            2127
#define	MTI_ATK6_10            2128
#define	MTI_ATK7_10            2129
#define	MTI_ATK8_10            2130

// Psykeeper wand combat motion
#define	MTI_STAND_11           2200
#define	MTI_IDLE1_11           2201
#define	MTI_IDLE2_11           2202
#define	MTI_WALK_11            2203
#define	MTI_BACK_11            2204
#define	MTI_RUN_11             2205
#define	MTI_DMG1_11            2206
#define	MTI_DMG2_11            2207
#define	MTI_DIE1_11            2208
#define	MTI_DMGLIVE_11         2209
#define	MTI_DMGDIE_11          2210
#define	MTI_DMGFLY_11          2211
#define	MTI_GROGGY_11          2212
#define	MTI_JUMP1_11           2213
#define	MTI_JUMP2_11           2214
#define	MTI_JUMP3_11           2215
#define	MTI_JUMP4_11           2216
#define	MTI_IN_11	       2217
#define	MTI_OUT_11	       2218
#define	MTI_SWIM_11            2219
#define	MTI_SIT_11             2220
#define	MTI_SITSTAND_11        2221
#define	MTI_GETUP_11           2222
#define	MTI_ATK_11             2223
#define	MTI_ATK5_11            2224
#define	MTI_ATK6_11            2225
#define	MTI_ATK7_11            2226
#define	MTI_ATK8_11            2227

// Elementor staff combat motion
#define	MTI_STAND_12           2300
#define	MTI_IDLE1_12           2301
#define	MTI_IDLE2_12           2302
#define	MTI_WALK_12            2303
#define	MTI_BACK_12            2304
#define	MTI_RUN_12             2305
#define	MTI_DMG1_12            2306
#define	MTI_DMG2_12            2307
#define	MTI_DIE1_12            2308
#define	MTI_DMGLIVE_12         2309
#define	MTI_DMGDIE_12          2310
#define	MTI_DMGFLY_12          2311
#define	MTI_GROGGY_12          2312
#define	MTI_JUMP1_12           2313
#define	MTI_JUMP2_12           2314
#define	MTI_JUMP3_12           2315
#define	MTI_JUMP4_12           2316
#define	MTI_IN_12	       2317
#define	MTI_OUT_12	       2318
#define	MTI_SWIM_12            2319
#define	MTI_SIT_12             2320
#define	MTI_SITSTAND_12        2321
#define	MTI_GETUP_12           2322
#define	MTI_ATK_12             2323
#define	MTI_ATK5_12            2324
#define	MTI_ATK6_12            2325
#define	MTI_ATK7_12            2326
#define	MTI_ATK8_12            2327

// Acrobat bow combat motion
#define	MTI_STAND_13	       2328
#define	MTI_IDLE1_13	       2329
#define	MTI_IDLE2_13	       2330
#define	MTI_WALK_13	       2331
#define	MTI_BACK_13	       2332
#define	MTI_RUN_13	       2333
#define	MTI_DMG1_13	       2334
#define	MTI_DMG2_13	       2335
#define	MTI_DIE1_13	       2336
#define	MTI_DMGLIVE_13	       2337
#define	MTI_DMGDIE_13	       2338
#define	MTI_DMGFLY_13	       2339
#define	MTI_GROGGY_13	       2340
#define	MTI_JUMP1_13	       2341
#define	MTI_JUMP2_13	       2342
#define	MTI_JUMP3_13	       2343
#define	MTI_JUMP4_13	       2344
#define	MTI_IN_13	       2345
#define	MTI_OUT_13	       2346
#define	MTI_SWIM_13 	       2347
#define	MTI_SIT_13	       2348
#define	MTI_SITSTAND_13	       2349
#define	MTI_GETUP_13	       2350
#define	MTI_ATK_13	       2351
#define	MTI_ATK5_13	       2352
#define	MTI_ATK6_13	       2353
#define	MTI_ATK7_13	       2354
#define	MTI_ATK8_13	       2355

// Acrobat yoyo combat motion
#define	MTI_STAND_14	       2356
#define	MTI_IDLE1_14	       2357
#define	MTI_IDLE2_14	       2358
#define	MTI_WALK_14	       2359
#define	MTI_BACK_14	       2360
#define	MTI_RUN_14	       2361
#define	MTI_DMG1_14	       2362
#define	MTI_DMG2_14	       2363
#define	MTI_DIE1_14	       2364
#define	MTI_DMGLIVE_14	       2365
#define	MTI_DMGDIE_14	       2366
#define	MTI_DMGFLY_14	       2367
#define	MTI_GROGGY_14	       2368
#define	MTI_JUMP1_14	       2369
#define	MTI_JUMP2_14	       2370
#define	MTI_JUMP3_14	       2371
#define	MTI_JUMP4_14	       2372
#define	MTI_IN_14	       2373
#define	MTI_OUT_14	       2374
#define	MTI_SWIM_14 	       2375
#define	MTI_SIT_14	       2376
#define	MTI_SITSTAND_14	       2377
#define	MTI_GETUP_14	       2378
#define	MTI_ATK1_14	       2379
#define	MTI_ATK2_14	       2380
#define	MTI_ATK5_14	       2381
#define	MTI_ATK6_14	       2382
#define	MTI_ATK7_14	       2383
#define	MTI_ATK8_14	       2384






// Added to specific motion to form complete motion index
// MTI_FDOWN1 = MTI_FSTAND1 + MTA_FDOWN
#define	MTA_FSTAND1         0 
#define	MTA_FIDLE1          1
#define	MTA_FIDLE2          2
#define	MTA_FLTURN1         3
#define	MTA_FLTURN2         4
#define	MTA_FRTURN1         5
#define	MTA_FRTURN2         6 
#define	MTA_FRUNNING1       7  
#define	MTA_FRUNNING2       8 
#define MTA_FDMG1			9
#define MTA_FATK1			10
#define MTA_FATK2			11
#define MTA_FATK3			12

// Skill motions begin here
// Vagrant group
#define MTI_VAG_ONE_CLEANHIT                1000
#define MTI_VAG_ONE_BRANDISH                1001
#define MTI_VAG_ONE_OVERCUTTER              1002

// Mercenary group
#define MTI_MER_ONE_SPLMASH                 1003
#define MTI_MER_ONE_KEENWHEEL               1004
#define MTI_MER_ONE_BLINDSIDE               1005
#define MTI_MER_ONE_SPECIAL     	1006
#define MTI_MER_ONE_SNAKE	        1007
#define MTI_MER_SHIELD_PROTECTION           1008
#define MTI_MER_SHIELD_PANBARRIER           1009
#define MTI_MER_ONE_BLOODYSTRIKE            1010 


// Assist group
#define MTI_ASS_HEAL_CASTING01              1043
#define MTI_ASS_HEAL_CASTING02              1044
#define MTI_ASS_HEAL_CASTING03              1045
#define MTI_ASS_CHEER_CASTING01             1046
#define MTI_ASS_CHEER_CASTING02             1047
#define MTI_ASS_CHEER_CASTING03             1048
#define MTI_ASS_RESURRECTION		    1049
#define MTI_ASS_RES_CASTING01		    1050
#define MTI_ASS_RES_CASTING02		    1051
#define MTI_ASS_RES_CASTING03		    1052
#define MTI_ASS_KNU_POWERFIST		    1053

// Magician group
#define MTI_MAG_FIRE_CASTING01		1063
#define MTI_MAG_FIRE_CASTING02		1064
#define MTI_MAG_FIRE_CASTING03		1065
#define MTI_MAG_WIND_CASTING01		1066
#define MTI_MAG_WIND_CASTING02		1067
#define MTI_MAG_WIND_CASTING03		1068




#define MTI_ASS_KNU_BURSTCRACK              1103 // Additional Assist knuckle skills
#define MTI_ASS_KNU_TAMPINGHOLE             1104 // Additional Assist knuckle skills


// Knight
#define	MTI_KNT_SUP_CASTING01			1105
#define	MTI_KNT_TWO_POWERSWING01		1106
#define	MTI_KNT_TWOSW_EARTHDIVIDER01	1107
#define	MTI_KNT_TWOSW_CHARGE01			1108
#define	MTI_KNT_TWOAX_PAINDEALER01		1109
#define	MTI_KNT_TWOAX_POWERSTUMP01		1110

// Blade
#define	MTI_BLD_DOUBLE_CROSSSTRIKE01		1111
#define	MTI_BLD_DOUBLE_ARMORPENETRATE01		1112
#define	MTI_BLD_DOUBLESW_SILENTSTRIKE01		1113
#define	MTI_BLD_DOUBLESW_BLADEDANCE01		1114
#define	MTI_BLD_DOUBLEAX_SPRINGATTAKE01		1115
#define	MTI_BLD_DOUBLEAX_HAWKATTAKE01		1116
#define	MTI_BLD_DOUBLE_SONICBLADE01		1117
#define	MTI_BLD_SUP_CASTING01			1118

// Ringmaster
#define	MTI_RIN_HEAL_CASTING01			1119
#define	MTI_RIN_HEAL_CASTING02			1120
#define	MTI_RIN_HEAL_CASTING03			1121
#define	MTI_RIN_SUP_CASTING01			1122
#define	MTI_RIN_SUP_CASTING02			1123
#define	MTI_RIN_SUP_CASTING03			1124
#define	MTI_RIN_HEAL_CURE01			1125
#define	MTI_RIN_HEAL_CURE02			1126
#define	MTI_RIN_HEAL_CURE03			1127
#define	MTI_RIN_SQU_CASTING01			1128
#define	MTI_RIN_SQU_CASTING02			1129
#define	MTI_RIN_SQU_CASTING03			1130
				
// Billposter
#define	MTI_BIL_KNU_BELIALSMESHING01			1131
#define	MTI_BIL_KNU_PIERCINGSERPENT01			1132
#define	MTI_BIL_KNU_BLOODFIST01			1133
#define	MTI_BIL_KNU_SONICHAND01			1134
#define	MTI_BIL_PST_CASTING01			1135
#define	MTI_BIL_PST_CASTING02			1136
#define	MTI_BIL_PST_CASTING03			1137
#define	MTI_BIL_PST_SQUARE01			1138
#define	MTI_BIL_PST_SQUARE02			1139
#define	MTI_BIL_PST_SQUARE03			1140

// Psykeeper
#define	MTI_PSY_NLG_CASTING01			1145
#define	MTI_PSY_NLG_CASTING02			1146
#define	MTI_PSY_NLG_CASTING03			1147
#define	MTI_PSY_PSY_PSYCHI01			1148
#define	MTI_PSY_PSY_PSYCHI02			1149
#define	MTI_PSY_PSY_PSYCHI03			1150
#define	MTI_PSY_PSY_SQUARE01			1151
#define	MTI_PSY_PSY_SQUARE02			1152
#define	MTI_PSY_PSY_SQUARE03			1153
				
// Elementor
#define	MTI_ELE_FIRE_CASTING01			1160
#define	MTI_ELE_FIRE_CASTING02			1161
#define	MTI_ELE_FIRE_CASTING03			1162
#define	MTI_ELE_ELECTRICITY_CASTING01			1163
#define	MTI_ELE_ELECTRICITY_CASTING02			1164
#define	MTI_ELE_ELECTRICITY_CASTING03			1165
#define	MTI_ELE_EARTH_CASTING01			1166
#define	MTI_ELE_EARTH_CASTING02			1167
#define	MTI_ELE_EARTH_CASTING03			1168
#define	MTI_ELE_WATER_CASTING01			1169
#define	MTI_ELE_WATER_CASTING02			1170
#define	MTI_ELE_WATER_CASTING03			1171
#define	MTI_ELE_WIND_CASTING01			1172
#define	MTI_ELE_WIND_CASTING02			1173
#define	MTI_ELE_WIND_CASTING03			1174
#define	MTI_ELE_MULTI_CASTING01			1175
#define	MTI_ELE_MULTI_CASTING02			1176
#define	MTI_ELE_MULTI_CASTING03			1177

// Acrobat
#define	MTI_ACR_SUP_CASTING01			1178
#define	MTI_ACR_BOW_JUNKBOW01			1179
#define	MTI_ACR_BOW_AIMEDSHOT01			1180
#define	MTI_ACR_YOYO_SLOWSTEP01			1181
#define	MTI_ACR_BOW_SILENTSHOT01		1182
#define	MTI_ACR_DEF_SUPPORT01			1183
#define	MTI_ACR_BOW_ARROWRAIN01			1184
#define	MTI_ACR_YOYO_CROSSLINE01		1185
#define	MTI_ACR_BOW_AUTOSHOT01			1186
#define	MTI_ACR_YOYO_SNITCH01			1187
#define	MTI_ACR_YOYO_COUNTER01			1188
#define	MTI_ACR_YOYO_DEADLYSWING01		1189
#define	MTI_ACR_YOYO_PULLING01			1190
#define MTI_ACR_YOYO_COUNTER02			1205

// Jester
#define	MTI_JST_SUP_CRITICALSWING01		1191
#define	MTI_JST_SUP_ENCHANT			1192
#define	MTI_JST_YOYO_BACKSTAB01			1193
#define	MTI_JST_YOYO_HITOFPENYA01		1194
#define	MTI_JST_YOYO_ESCAPE01			1195
#define	MTI_JST_YOYO_VATALSTAB01		1196

// Ranger
#define	MTI_RAG_SUP_FASTATTACK01		1197
#define	MTI_RAG_BOW_ICEARROW01			1198
#define	MTI_RAG_BOW_FLAMEARROW01		1199
#define	MTI_RAG_BOW_PIRCINGARROW01		1200
#define	MTI_RAG_BOW_POISONARROW01		1201
#define	MTI_RAG_BOW_SILENTARROW01		1202
#define	MTI_RAG_SUP_NATURE01			1203
#define	MTI_RAG_BOW_TRIPLESHOT01		1204






/*
// Object interaction and reaction motions, Lv1 basic gestures
#define Shade eyes from sun
#define Look up at sun
#define Shout (chat shout motion)
#define Shake head to indicate no
#define Nod to indicate yes
#define Shrug
#define Scratch head
#define Sit on chair
#define Lie on bed
#define Lean against wall

// Style Lv2: everyday gestures
#define Greet
#define Shake hands
#define Show respect
#define Cheer
#define Shout
#define Stretch neck
#define Sit on chair
#define Threaten with fist
#define Sit down
#define Lie spread out
#define Sit cross-legged
#define Kneel
#define Knighting pose
#define Sit with legs crossed
#define Think

// Style Lv2: gestures
// Style Lv3: affection
#define Light kiss
#define Nudge with elbow
#define Affectionate tap on chest
#define Whisper in ear
#define French kiss
#define Lift in arms
#define Piggyback

// Basic dance motions
#define Basic dance 1
#define Basic dance 2
#define Basic dance 3
#define Basic dance 4
#define Basic dance 5
#define Basic dance 6
// Style Lv4: professional dance
// Style Lv4: yoga
// Martial arts
// Gymnastics
// Mass games
// Hand signals
// Greetings
#define Salute
#define Nod in greeting
#define Bow 90 degrees
#define Deep bow
#define Woman lifts dress slightly; man removes hat in greeting
#define Wave
#define 

// Acrobatics
#define Tumble
#define Spin once in air and land
#define Jump forward and roll
#define 
// Sports
// Fighting
// Emotional expression

#define Hold chest (affection)
#define Blow a kiss
#define Cheer
#define Think
#define Crack knuckles
#define Wave hand dismissively
#define Hold head in despair
#define Cover ears and shake head
#define Jump for joy
#define Raise both arms in celebration
#define Cover mouth in surprise
#define Laugh
#define Get angry

// Taunts
#define Threaten with clenched fist
#define Throw a straight punch toward opponent
#define Boxing stance, straight punch, hook
#define Slap
#define Kiss my ass
#define Insulting finger gesture
#define Come on
#define Raise and lower foot
#define 

Magic tricks
Mime
// Style Lv5: gestures
// Style Lv6: gestures
// Style Lv7: cnat


*/

/*
#define MTI_DRAWSWORDONE       40  // Draw sword
#define MTI_DRAWSWORDTWO       41  // Draw sword
#define MTI_DRAWAXEONE         42  // Draw axe
#define MTI_DRAWAXETWO         43  // Draw axe
#define MTI_DRAWSPEARONE       44  // Draw spear
#define MTI_DRAWSPEARTWO       45  // Draw spear
#define MTI_DRAWGUNONE         46  // Draw gun
#define MTI_DRAWGUNTWO         47  // Draw gun
#define MTI_DRAWRIFLEONE       48  // Draw rifle (original annotation)
#define MTI_DRAWRIFLETWO       49  // Draw rifle (original annotation)
#define MTI_DRAWWHIPONE        50  // Draw rifle (original annotation)
#define MTI_DRAWWHIPTWO        51  // Draw rifle (original annotation)
#define MTI_DRAWSTAFFONE       52  // Draw rifle (original annotation)
#define MTI_DRAWSTAFFTWO       53  // Draw rifle (original annotation)
#define MTI_DRAWCROSSBOW       52  // Draw rifle (original annotation)
#define MTI_DRAWBOW            52  // Draw rifle (original annotation)


// Combat
#define MTI_ATK_SWD_ONE_HOR    100  //  
#define MTI_ATK_SWD_ONE_VER    101  //  
#define MTI_ATK_SWD_ONE_DIA    102  //  
#define MTI_ATK_SWD_ONE_THR    103  //  
#define MTI_ATK_SWD_TWO_HOR    104  //  
#define MTI_ATK_SWD_TWO_VER    105  //  
#define MTI_ATK_SWD_TWO_DIA    106  //  
#define MTI_ATK_SWD_TWO_THR    107  //  
#define MTI_ATK_SWD_DUA_HOR    108  //  
#define MTI_ATK_SWD_DUA_VER    109  //  
#define MTI_ATK_SWD_DUA_DIA    110  //  
#define MTI_ATK_SWD_DUA_THR    111  //  
#define MTI_ATK_AXE_ONE_HOR    112  //  
#define MTI_ATK_AXE_ONE_VER    113  //  
#define MTI_ATK_AXE_ONE_DIA    114  //  
#define MTI_ATK_AXE_ONE_THR    115  //    
#define MTI_ATK_AXE_ONE_HOR    116  //  
#define MTI_ATK_AXE_ONE_VER    117  //  
#define MTI_ATK_AXE_ONE_DIA    118  //  
#define MTI_ATK_AXE_ONE_THR    119  //  
#define MTI_ATK_AXE_ONE_HOR    120  //  
#define MTI_ATK_AXE_ONE_VER    121  //  
#define MTI_ATK_AXE_ONE_DIA    122  //  
#define MTI_ATK_AXE_ONE_THR    123  //  
#define MTI_ATK_AXE_TWO_HOR    124  //  
#define MTI_ATK_AXE_TWO_VER    125  //  
#define MTI_ATK_AXE_TWO_DIA    126  //  
#define MTI_ATK_AXE_TWO_THR    127  //  
#define MTI_ATK_AXE_TWO_HOR    128  //  
#define MTI_ATK_AXE_TWO_VER    129  //  
#define MTI_ATK_AXE_TWO_DIA    130  //    
#define MTI_ATK_AXE_TWO_THR    131  //  
#define MTI_ATK_TOOL_ONE_HOR   132  //  
#define MTI_ATK_TOOL_ONE_VER   133  //  
#define MTI_ATK_TOOL_ONE_DIA   134  //  
#define MTI_ATK_TOOL_ONE_THR   135  //  
#define MTI_ATK_SPEAR_TWO_HOR  136  //  
#define MTI_ATK_SPEAR_TWO_VER  137  //  
#define MTI_ATK_SPEAR_TWO_DIA  138  //  
#define MTI_ATK_SPEAR_TWO_THR  139  //  
#define MTI_ATK_STAFF_TWO_HOR  140  //  
#define MTI_ATK_STAFF_TWO_VER  141  //  
#define MTI_ATK_STAFF_TWO_DIA  142  //  
#define MTI_ATK_STAFF_TWO_THR  143  //  
#define MTI_ATK_WHIP_TWO_HOR   144  //  
#define MTI_ATK_WHIP_TWO_VER   145  //    
#define MTI_ATK_WHIP_TWO_DIA   146  //  
#define MTI_ATK_WHIP_TWO_THR   147  //  
#define MTI_ATK_THROWGRE       148  //  
#define MTI_ATK_THROWDART      149  //    
#define MTI_ATK_BOW            150  //  
#define MTI_ATK_CROSSBOW       151  //  
#define MTI_ATK_GUNONEPIS      152  //  
#define MTI_ATK_GUNDUALPIS     153  //  
#define MTI_ATK_GUNRIFLE       154  //  
#define MTI_ATK_GUNMACIN       155  //  
#define MTI_ATK_GUNLAUN        156  //  
  */

// parts
#define HAIRMESH_01                            0
#define HAIRMESH_02                            1
#define HAIRMESH_03                            2
#define HAIRMESH_04                            3
#define HAIRMESH_05                            4
#define HAIRMESH_06                            5
#define HAIRMESH_07                            6
#define HAIRMESH_08                            7
#define HAIRMESH_09                            8
#define HAIRMESH_10                            9

#define SKINSET_01                             0
#define SKINSET_02                             1
#define SKINSET_03                             2
#define SKINSET_04                             3
#define SKINSET_05                             4

#define HEADTEXTURE_NORMAL                     0
#define HEADTEXTURE_SMILE                      1
#define HEADTEXTURE_RAGE                       2

#define MAX_HEAD                               5
#define MAX_HAIR                               10
#define MAX_BASE_HAIR                          5
#define MAX_SKIN                               2

#endif  
  

