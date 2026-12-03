/*
Item generation check succeeds -> generate up to maximum item count, 25% money
		 Fails -> no items, 100% money

DropItem() maximum is 32 entries; do not add more calls than that.
- DropEvenitem depends on Dropitem count
DropKind() maximum is 64 entries; do not add more calls than that.
DropQuestItem() maximum is 16 entries

MVI_MONSTER
{
	Maxitem = maximum generated count;
	DropItem(specific item index, probability out of 3000000000, additional item level, generated count);
	Place low-probability entries first so rare items are included
	with priority in the generated count.
	DropGold(Min, Max);
	QuestItem(which quest, quest state, quest item awarded, probability, quantity);
	
	m_dwAttackMoveDelay = 0; // Movement delay (milliseconds)
	m_dwRunawayDelay = 1000; // Escape delay (milliseconds)
	SetRunAway( HP(percent) );//, NPC Index (0 means no helper), count (0 means all) );
	Current HP, helper monster index, number of monsters to call (0 means all detected nearby)
	If no helper is needed, set index to 0
	SetCallHelper( HP(Percent), NPC(Index), count (0 means all), bParty(TRUE,FALSE, target a member of the player party) ); 
	m_nAttackFirstRange = 10; // Aggressive monster scan range in meters
}

AI
{
    Scan jon (jobNum) range (num) quest (QuestID) item (ItemID) chao (100,101) s
    Attack (%) cunning (Hi,sam,low)                B
    Recovery (%) (%) (%) (u/m/a)                   B
    Summon (freq) (%) (num) (code) (num) (code)    B  
    Rangeattack (X)                                B 
    Keeprangeattack (Range)                        B  
    Evade (%)                                      B
    Helper   (freq) (sr) (num) (mtype)             B
    Berserk  (hp) (%)                              B
    Randomtarget  used when selected first        B 
    teleport (freq) (X,Y or 1~5) (mana) (batt)     M
    Loot     (d) (X,Y) (code) (?)                  M
       
}

Number 		Probability		Monsters per one drop
9375		0.0003125%	320000
18750		0.000625%	160000
37500		0.00125%	80000
75000		0.0025%		40000
150000		0.005%		20000
300000		0.01%		10000
1000000		0.0333%		3000
1875000		0.0625%		1600
3000000		0.1%		1000
3750000		0.125%		800
5000000		0.166%		600
7500000		0.25%		400
15000000	0.5%		200
30000000	1%		100
300000000	10%		10
3000000000	100%		1
*/

MI_AIBATT1
{
	Maxitem = 2;
	DropGold(6, 9);
	DropKind(IK3_SWD, 1, 3);
	DropKind(IK3_SUIT, 1, 3);
	DropKind(IK3_GAUNTLET, 1, 3);
	DropKind(IK3_SHIELD, 1, 3);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_TWINKLESTONE, 300000000, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 2000;
	m_dwRunawayDelay = 3000;
	m_nAttackFirstRange = 8;
   
        AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
			evade 5
                    }
		#move
		    {
			Loot d 5
		    }	
   	}               
}
MI_AIBATT2
{
	Maxitem = 2;
	DropGold(6, 9);
	DropKind(IK3_HELMET, 1, 2);
	DropKind(IK3_GAUNTLET, 1, 2);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 

	DropItem(II_GEN_GEM_GEM_TWINKLESTONE, 200000000, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan 
                    }
		#battle
		    {
			Attack cunning low
                               
                    }
		#move
		    {
			Loot d 5
		    }	
   	}               
}
MI_AIBATT3
{
	Maxitem = 2;
	DropGold(8, 11);
	DropKind(IK3_SWD, 1, 3);
	DropKind(IK3_HELMET, 1, 3);
	DropKind(IK3_SUIT, 1, 3);
	DropKind(IK3_GAUNTLET, 1, 3);
	DropKind(IK3_BOOTS, 1, 3);
	DropKind(IK3_SHIELD, 1, 3);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_TWINKLESTONE, 200000000, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

      	AI
	{
		#Scan
                    {
			scan range 8
                    }
		#battle
		    {
			Attack cunning low
                             
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_AIBATT4
{
	Maxitem = 5;
	DropGold(78, 113);
	DropKind(IK3_SWD, 1, 6);
	DropKind(IK3_HELMET, 1, 6);
	DropKind(IK3_SUIT, 1, 6);
	DropKind(IK3_GAUNTLET, 1, 6);
	DropKind(IK3_BOOTS, 1, 6);
	DropKind(IK3_SHIELD, 1, 6);
	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_TWINKLESTONE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_TWINKLESTONE, 1000000000, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);


	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	SetRunAway( 10, MI_AIBATT2, 5 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
			Recovery 10 50 100 m
			evade 20
                                                            
                    }
		#move
		    {
			Loot d 5
		    }	
   	}               
}
MI_MUSHPANG1
{
	Maxitem = 2;
	DropGold(9, 13);
	DropKind(IK3_SWD, 3, 5);
	DropKind(IK3_SUIT, 3, 5);
	DropKind(IK3_GAUNTLET, 3, 5);
	DropKind(IK3_SHIELD, 3, 5);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 	
	DropItem(II_GEN_GEM_GEM_FORFORM, 300000000, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 2000;
	m_dwRunawayDelay = 3000;
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan range 6
                    }
		#battle
		    {
			Attack			                   
                    }
		#move
		    {
			Loot d 5
		    }	
   	}               
}
MI_MUSHPANG2
{
	Maxitem = 2;
	DropGold(9, 13);
	DropKind(IK3_HELMET, 3, 4);
	DropKind(IK3_GAUNTLET, 3, 4);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 
	DropItem(II_GEN_GEM_GEM_FORFORM, 200000000, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        evade 10
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_MUSHPANG3
{
	Maxitem = 2;
	DropGold(10, 15);
	DropKind(IK3_SWD, 3, 5);
	DropKind(IK3_HELMET, 3, 5);
	DropKind(IK3_SUIT, 3, 5);
	DropKind(IK3_GAUNTLET, 3, 5);
	DropKind(IK3_BOOTS, 3, 5);
	DropKind(IK3_SHIELD, 3, 5);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 
	DropItem(II_GEN_GEM_GEM_FORFORM, 200000000, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;
	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_MUSHPANG4 
{
	Maxitem = 5;
	DropGold(100, 146);
	DropItem(II_ARM_ARM_SHI_LIGHT, 83320, 0, 1);
	DropKind(IK3_SWD, 3, 8);
	DropKind(IK3_HELMET, 3, 8);
	DropKind(IK3_SUIT, 3, 8);
	DropKind(IK3_GAUNTLET, 3, 8);
	DropKind(IK3_BOOTS, 3, 8);
	DropKind(IK3_SHIELD, 3, 8);
	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_FORFORM, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_FORFORM, 1000000000, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_LOLLIPOP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	SetRunAway( 10, MI_MUSHPANG2, 5 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        evade 20
			Recovery 20 50 100 m
                                    
                    }
		#move
		    {
			Loot d 4
		    }	
   	}               
}
MI_BURUDENG1
{
	Maxitem = 2;
	DropGold(11, 16);
	DropKind(IK3_SWD, 5, 7);
	DropKind(IK3_SUIT, 5, 7);
	DropKind(IK3_GAUNTLET, 5, 7);
	DropKind(IK3_SHIELD, 5, 7);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_PALIN, 300000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                                
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_BURUDENG2
{
	Maxitem = 2;
	DropGold(11, 16);
	DropKind(IK3_HELMET, 5, 6);
	DropKind(IK3_GAUNTLET, 5, 6);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_PALIN, 200000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack
			                                                         
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_BURUDENG3
{
	Maxitem = 2;
	DropGold(12, 18);
	DropKind(IK3_SWD, 5, 7);
	DropKind(IK3_HELMET, 5, 7);
	DropKind(IK3_SUIT, 5, 7);
	DropKind(IK3_GAUNTLET, 5, 7);
	DropKind(IK3_BOOTS, 5, 7);
	DropKind(IK3_SHIELD, 5, 7);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_PALIN, 200000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_BURUDENG4
{
	Maxitem = 5;
	DropGold(123, 178);
	DropItem(II_GEN_JEW_NEC_HPNECKLACE01, 8332000, 0, 1);
	DropItem(II_GEN_JEW_NEC_MPNECKLACE01, 8332000, 0, 1);
	DropItem(II_ARM_ARM_SHI_BATTLE, 83320, 0, 1);
	DropKind(IK3_SWD, 5, 10);
	DropKind(IK3_HELMET, 5, 10);
	DropKind(IK3_SUIT, 5, 10);
	DropKind(IK3_GAUNTLET, 5, 10);
	DropKind(IK3_BOOTS, 5, 10);
	DropKind(IK3_SHIELD, 5, 10);
	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%
	
	DropItem(II_GEN_GEM_GEM_PALIN, 750000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_PALIN, 750000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        evade 30
                        
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_PUKEPUKE1
{
	Maxitem = 2;
	DropGold(14, 20);
	DropKind(IK3_SWD, 7, 9);
	DropKind(IK3_SUIT, 7, 9);
	DropKind(IK3_GAUNTLET, 7, 9);
	DropKind(IK3_SHIELD, 7, 9);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_CHUPIM, 300000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 750;
	SetRunAway( 10, 0, 1 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack
                                                            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_PUKEPUKE2
{
	Maxitem = 2;
	DropGold(14, 20);
	DropKind(IK3_HELMET, 7, 8);
	DropKind(IK3_GAUNTLET, 7, 8);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_CHUPIM, 200000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 750;
	SetRunAway( 10, MI_BURUDENG3, 1 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low               
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_PUKEPUKE3
{
	Maxitem = 2;
	DropGold(16, 23);
	DropKind(IK3_SWD, 7, 9);
	DropKind(IK3_HELMET, 7, 9);
	DropKind(IK3_SUIT, 7, 9);
	DropKind(IK3_GAUNTLET, 7, 9);
	DropKind(IK3_BOOTS, 7, 9);
	DropKind(IK3_SHIELD, 7, 9);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_CHUPIM, 200000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 750;
	SetRunAway( 10, 0, 1 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack                       
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_PUKEPUKE4
{
	Maxitem = 5;
	DropGold(145, 211);
	DropItem(II_GEN_JEW_NEC_FPNECKLACE01, 8332000, 0, 1);
	DropItem(II_WEA_SWO_KEHIN, 83320, 0, 1);
	DropItem(II_WEA_CHEE_MERYL, 83320, 0, 1);
	DropItem(II_WEA_WAN_NEFUME, 83320, 0, 1);
	DropItem(II_WEA_STA_SHUPRIM, 83320, 0, 1);
	DropItem(II_WEA_KNU_PAZION, 83320, 0, 1);
	DropItem(II_WEA_AXE_GRABBER, 83320, 0, 1);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%

	DropKind(IK3_SWD, 7, 12);
	DropKind(IK3_HELMET, 7, 12);
	DropKind(IK3_SUIT, 7, 12);
	DropKind(IK3_GAUNTLET, 7, 12);
	DropKind(IK3_BOOTS, 7, 12);
	DropKind(IK3_SHIELD, 7, 12);
	DropItem(II_GEN_GEM_GEM_CHUPIM, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_CHUPIM, 1000000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	SetRunAway( 10, MI_PUKEPUKE1, 5 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_PEAKYTURTLE1
{
	Maxitem = 2;
	DropGold(16, 23);
	DropKind(IK3_SWD, 6, 10);
	DropKind(IK3_AXE, 6, 10);
	DropKind(IK3_SUIT, 6, 10);
	DropKind(IK3_GAUNTLET, 6, 10);
	DropKind(IK3_SHIELD, 6, 10);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_PEAKYRIND, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL100,  110000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 20 cunning hi
                                                            
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_PEAKYTURTLE2
{
	Maxitem = 2;
	DropGold(16, 23);
	DropKind(IK3_HELMET, 6, 9);
	DropKind(IK3_GAUNTLET, 6, 9);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_PEAKYRIND, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL100,  110000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 10 cunning low			
                                                            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_PEAKYTURTLE3
{
	Maxitem = 2;
	DropGold(17, 25);

	DropKind(IK3_SWD, 6, 10);
	DropKind(IK3_AXE, 6, 10);
	DropKind(IK3_HELMET, 6, 10);
	DropKind(IK3_SUIT, 6, 10);
	DropKind(IK3_GAUNTLET, 6, 10);
	DropKind(IK3_BOOTS, 6, 10);
	DropKind(IK3_SHIELD, 6, 10);
		
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_PEAKYRIND, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL100,  110000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                             
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_PEAKYTURTLE4
{
	Maxitem = 5;
	DropGold(156, 227);

	DropKind(IK3_SWD, 6, 13);
	DropKind(IK3_AXE, 6, 13);
	DropKind(IK3_HELMET, 6, 13);
	DropKind(IK3_SUIT, 6, 13);
	DropKind(IK3_GAUNTLET, 6, 13);
	DropKind(IK3_BOOTS, 6, 13);
	DropKind(IK3_SHIELD, 6, 13);
	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_PEAKYRIND, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_PEAKYRIND, 1000000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL100,  110000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSKEWER, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        berserk 30 1.2  
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_DEMIAN1
{
	Maxitem = 2;
	DropGold(17, 25);
	DropKind(IK3_SWD, 7, 11);
	DropKind(IK3_AXE, 7, 11);
	DropKind(IK3_SUIT, 7, 11);
	DropKind(IK3_GAUNTLET, 7, 11);
	DropKind(IK3_SHIELD, 7, 11);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1
	DropItem(II_GEN_GEM_GEM_MOP, 300000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 750;
	SetRunAway( 10, 0, 1 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning hi
                        Evade 15                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_DEMIAN2
{
	Maxitem = 2;
	DropGold(17, 25);
	DropKind(IK3_HELMET, 7, 10);
	DropKind(IK3_GAUNTLET, 7, 10);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 750;
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack                              
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_DEMIAN3
{
	Maxitem = 2;
	DropGold(19, 27);
	DropKind(IK3_SWD, 7, 11);
	DropKind(IK3_AXE, 7, 11);
	DropKind(IK3_HELMET, 7, 11);
	DropKind(IK3_SUIT, 7, 11);
	DropKind(IK3_GAUNTLET, 7, 11);
	DropKind(IK3_BOOTS, 7, 11);
	DropKind(IK3_SHIELD, 7, 11);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1
	DropItem(II_GEN_GEM_GEM_MOP, 200000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 750;
	SetRunAway( 10, 0, 1 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                                                            
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_DEMIAN4
{
	Maxitem = 5;
	DropGold(168, 243);
	DropKind(IK3_SWD, 7, 14);
	DropKind(IK3_AXE, 7, 14);
	DropKind(IK3_HELMET, 7, 14);
	DropKind(IK3_SUIT, 7, 14);
	DropKind(IK3_GAUNTLET, 7, 14);
	DropKind(IK3_BOOTS, 7, 14);
	DropKind(IK3_SHIELD, 7, 14);
	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_MOP, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_MOP, 1000000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ORANGEJUIICE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                                            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_DORIDOMA1
{
	Maxitem = 2;
	DropGold(20, 30);
	DropKind(IK3_SWD, 9, 13);
	DropKind(IK3_AXE, 9, 13);
	DropKind(IK3_SUIT, 9, 13);
	DropKind(IK3_GAUNTLET, 9, 13);
	DropKind(IK3_SHIELD, 9, 13);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_POPORAM, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL100,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIRST, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_POT_POT_ANTIDOTE, 150000000, 0, 1);
	
	m_nAttackFirstRange = 8;

        AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        evade 20            
                    }
		#move
		    {
			
		    }	
   	}                 
}
MI_DORIDOMA2
{
	Maxitem = 2;
	DropGold(20, 30);
	DropKind(IK3_HELMET, 9, 12);
	DropKind(IK3_GAUNTLET, 9, 12);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_POPORAM, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL100,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIRST, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_POT_POT_ANTIDOTE, 150000000, 0, 1);

	m_nAttackFirstRange = 8;

        AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}                  
}
MI_DORIDOMA3
{
	Maxitem = 2;
	DropGold(22, 32);
	DropKind(IK3_SWD, 9, 13);
	DropKind(IK3_AXE, 9, 13);
	DropKind(IK3_HELMET, 9, 13);
	DropKind(IK3_SUIT, 9, 13);
	DropKind(IK3_GAUNTLET, 9, 13);
	DropKind(IK3_BOOTS, 9, 13);
	DropKind(IK3_SHIELD, 9, 13);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_POPORAM, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL100,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIRST, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_POT_POT_ANTIDOTE, 150000000, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack                                   
                    }
		#move
		    {
			
		    }	
   	}
}
MI_DORIDOMA4
{
	Maxitem = 5;
	DropGold(196, 284);

	DropItem(II_GEN_JEW_NEC_HPNECKLACE02, 4166000, 0, 1);

	DropKind(IK3_SWD, 9, 16);
	DropKind(IK3_AXE, 9, 16);
	DropKind(IK3_HELMET, 9, 16);
	DropKind(IK3_SUIT, 9, 16);
	DropKind(IK3_GAUNTLET, 9, 16);
	DropKind(IK3_BOOTS, 9, 16);
	DropKind(IK3_SHIELD, 9, 16);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_POPORAM, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_POPORAM, 1000000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL100,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIRST, 420000000, 0, 1);
	DropItem(II_GEN_POT_POT_ANTIDOTE, 150000000, 0, 1);
	
	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	SetRunAway( 10, MI_DORIDOMA1, 2 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 20 1.2            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_LAWOLF1
{
	Maxitem = 2;
	DropGold(24, 34);
	DropKind(IK3_SWD, 11, 15);
	DropKind(IK3_AXE, 11, 15);
	DropKind(IK3_CHEERSTICK, 11, 15);
	DropKind(IK3_KNUCKLEHAMMER, 11, 15);
	DropKind(IK3_WAND, 11, 15);
	DropKind(IK3_STAFF, 11, 15);
	DropKind(IK3_SUIT, 11, 15);
	DropKind(IK3_GAUNTLET, 11, 15);
	DropKind(IK3_SHIELD, 11, 15);
	DropKind(IK3_BOW, 11, 15);
	DropKind(IK3_YOYO, 11, 15);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_SLAIN, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        Evade 30            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_LAWOLF2
{
	Maxitem = 2;
	DropGold(24, 34);
	DropKind(IK3_HELMET, 11, 14);
	DropKind(IK3_GAUNTLET, 11, 14);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack                            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_LAWOLF3
{
	Maxitem = 2;
	DropGold(26, 38);
	DropKind(IK3_SWD, 11, 15);
	DropKind(IK3_AXE, 11, 15);
	DropKind(IK3_CHEERSTICK, 11, 15);
	DropKind(IK3_KNUCKLEHAMMER, 11, 15);
	DropKind(IK3_WAND, 11, 15);
	DropKind(IK3_STAFF, 11, 15);
	DropKind(IK3_HELMET, 11, 15);
	DropKind(IK3_SUIT, 11, 15);
	DropKind(IK3_GAUNTLET, 11, 15);
	DropKind(IK3_BOOTS, 11, 15);
	DropKind(IK3_SHIELD, 11, 15);
	DropKind(IK3_BOW, 11, 15);
	DropKind(IK3_YOYO, 11, 15);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_GEM_GEM_SLAIN, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack sam                                                           
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_LAWOLF4
{
	Maxitem = 5;
	DropGold(201, 292);

	DropItem(II_GEN_JEW_NEC_MPNECKLACE02, 4166000, 0, 1);

	DropKind(IK3_SWD, 11, 18);
	DropKind(IK3_AXE, 11, 18);
	DropKind(IK3_CHEERSTICK, 11, 18);
	DropKind(IK3_KNUCKLEHAMMER, 11, 18);
	DropKind(IK3_WAND, 11, 18);
	DropKind(IK3_STAFF, 11, 18);
	DropKind(IK3_HELMET, 11, 18);
	DropKind(IK3_SUIT, 11, 18);
	DropKind(IK3_GAUNTLET, 11, 18);
	DropKind(IK3_BOOTS, 11, 18);
	DropKind(IK3_SHIELD, 11, 18);
	DropKind(IK3_BOW, 11, 18);
	DropKind(IK3_YOYO, 11, 18);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_SLAIN, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_SLAIN, 1000000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BISCUIT, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	SetRunAway( 20, MI_LAWOLF1, 3 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 10 1.2            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_FEFERN1
{
	Maxitem = 2;
	DropGold(28, 40);
	DropKind(IK3_SWD, 13, 17);
	DropKind(IK3_AXE, 13, 17);
	DropKind(IK3_CHEERSTICK, 13, 17);
	DropKind(IK3_KNUCKLEHAMMER, 13, 17);
	DropKind(IK3_WAND, 13, 17);
	DropKind(IK3_STAFF, 13, 17);
	DropKind(IK3_SUIT, 13, 17);
	DropKind(IK3_GAUNTLET, 13, 17);
	DropKind(IK3_SHIELD, 13, 17);
	DropKind(IK3_BOW, 11, 17);
	DropKind(IK3_YOYO, 11, 17);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_TARINROOT, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        evade 10            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_FEFERN2
{
	Maxitem = 2;
	DropGold(28, 40);
	DropKind(IK3_HELMET, 13, 16);
	DropKind(IK3_GAUNTLET, 13, 16);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_TARINROOT, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 20 cunning sam
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_FEFERN3
{
	Maxitem = 2;
	DropGold(28, 40);
	DropKind(IK3_SWD, 13, 17);
	DropKind(IK3_AXE, 13, 17);
	DropKind(IK3_CHEERSTICK, 13, 17);
	DropKind(IK3_KNUCKLEHAMMER, 13, 17);
	DropKind(IK3_WAND, 13, 17);
	DropKind(IK3_STAFF, 13, 17);
	DropKind(IK3_HELMET, 13, 17);
	DropKind(IK3_SUIT, 13, 17);
	DropKind(IK3_GAUNTLET, 13, 17);
	DropKind(IK3_BOOTS, 13, 17);
	DropKind(IK3_SHIELD, 13, 17);
	DropKind(IK3_BOW, 11, 17);
	DropKind(IK3_YOYO, 11, 17);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_TARINROOT, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam
                        
                        berserk 20 1.25           
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_FEFERN4
{
	Maxitem = 5;
	DropGold(207, 300);

	DropItem(II_GEN_JEW_NEC_FPNECKLACE02, 4166000, 0, 1);

	DropKind(IK3_SWD, 13, 20);
	DropKind(IK3_AXE, 13, 20);
	DropKind(IK3_CHEERSTICK, 13, 20);
	DropKind(IK3_KNUCKLEHAMMER, 13, 20);
	DropKind(IK3_WAND, 13, 20);
	DropKind(IK3_STAFF, 13, 20);
	DropKind(IK3_HELMET, 13, 20);
	DropKind(IK3_SUIT, 13, 20);
	DropKind(IK3_GAUNTLET, 13, 20);
	DropKind(IK3_BOOTS, 13, 20);
	DropKind(IK3_SHIELD, 13, 20);
	DropKind(IK3_BOW, 13, 20);
	DropKind(IK3_YOYO, 13, 20);

	DropItem(II_GEN_GEM_GEM_TARINROOT, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_TARINROOT, 1000000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack
                          
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_NYANGNYANG1
{
	Maxitem = 2;
	DropGold(28, 41);
	DropKind(IK3_SWD, 15, 19);
	DropKind(IK3_AXE, 15, 19);
	DropKind(IK3_CHEERSTICK, 15, 19);
	DropKind(IK3_KNUCKLEHAMMER, 15, 19);
	DropKind(IK3_WAND, 15, 19);
	DropKind(IK3_STAFF, 15, 19);
	DropKind(IK3_SUIT, 15, 19);
	DropKind(IK3_GAUNTLET, 15, 19);
	DropKind(IK3_SHIELD, 15, 19);
	DropKind(IK3_BOW, 15, 19);
	DropKind(IK3_YOYO, 15, 19);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_STARSTONE, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning hi  
                        evade 10            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_NYANGNYANG2
{
	Maxitem = 2;
	DropGold(28, 41);
	DropKind(IK3_HELMET, 15, 18);
	DropKind(IK3_GAUNTLET, 15, 18);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_STARSTONE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	SetRunAway( 10, 0, 1 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 30 cunning sam
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_NYANGNYANG3
{
	Maxitem = 2;
	DropGold(28, 41);
	DropItem(II_ARM_ARM_SHI_FURY, 83320, 0, 1);
	DropKind(IK3_SWD, 15, 19);
	DropKind(IK3_AXE, 15, 19);
	DropKind(IK3_CHEERSTICK, 15, 19);
	DropKind(IK3_KNUCKLEHAMMER, 15, 19);
	DropKind(IK3_WAND, 15, 19);
	DropKind(IK3_STAFF, 15, 19);
	DropKind(IK3_HELMET, 15, 19);
	DropKind(IK3_SUIT, 15, 19);
	DropKind(IK3_GAUNTLET, 15, 19);
	DropKind(IK3_BOOTS, 15, 19);
	DropKind(IK3_SHIELD, 15, 19);
	DropKind(IK3_BOW, 15, 19);
	DropKind(IK3_YOYO, 15, 19);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_STARSTONE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_NYANGNYANG4
{
	Maxitem = 3;
	DropGold(212, 308);
	DropItem(II_WEA_SWO_ARKON, 83320, 0, 1);
	DropItem(II_WEA_CHEE_GRIM, 83320, 0, 1);
	DropItem(II_WEA_WAN_DIA, 83320, 0, 1);
	DropItem(II_WEA_STA_VEGA, 83320, 0, 1);
	DropItem(II_WEA_KNU_BABIL, 83320, 0, 1);
	DropItem(II_WEA_AXE_KARHEM, 83320, 0, 1);
	DropItem(II_GEN_JEW_RIN_STRRING01, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING01, 4166000, 0, 1);

	DropKind(IK3_SWD, 15, 22);
	DropKind(IK3_AXE, 15, 22);
	DropKind(IK3_CHEERSTICK, 15, 22);
	DropKind(IK3_KNUCKLEHAMMER, 15, 22);
	DropKind(IK3_WAND, 15, 22);
	DropKind(IK3_STAFF, 15, 22);
	DropKind(IK3_HELMET, 15, 22);
	DropKind(IK3_SUIT, 15, 22);
	DropKind(IK3_GAUNTLET, 15, 22);
	DropKind(IK3_BOOTS, 15, 22);
	DropKind(IK3_SHIELD, 15, 22);
	DropKind(IK3_BOW, 15, 22);
	DropKind(IK3_YOYO, 15, 22);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_STARSTONE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_STARSTONE, 1000000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SECOND, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                        Berserk 20 1.4            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_BANG1
{
	Maxitem = 2;
	DropGold(29, 42);
	DropKind(IK3_SWD, 17, 21);
	DropKind(IK3_AXE, 17, 21);
	DropKind(IK3_CHEERSTICK, 17, 21);
	DropKind(IK3_KNUCKLEHAMMER, 17, 21);
	DropKind(IK3_WAND, 17, 21);
	DropKind(IK3_STAFF, 17, 21);
	DropKind(IK3_SUIT, 17, 21);
	DropKind(IK3_GAUNTLET, 17, 21);
	DropKind(IK3_SHIELD, 17, 21);
	DropKind(IK3_BOW, 17, 21);
	DropKind(IK3_YOYO, 17, 21);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_GOLDENWING, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 30 cunning sam 
                                    
                    }
		#move
		    {
			loot d 4
		    }	
   	}               
}
MI_BANG2
{
	Maxitem = 2;
	DropGold(29, 42);
	DropKind(IK3_HELMET, 17, 20);
	DropKind(IK3_GAUNTLET, 17, 20);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_GOLDENWING, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 10  
                        berserk 20 1.2            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_BANG3
{
	Maxitem = 2;
	DropGold(29, 42);
	DropKind(IK3_SWD, 17, 21);
	DropKind(IK3_AXE, 17, 21);
	DropKind(IK3_CHEERSTICK, 17, 21);
	DropKind(IK3_KNUCKLEHAMMER, 17, 21);
	DropKind(IK3_WAND, 17, 21);
	DropKind(IK3_STAFF, 17, 21);
	DropKind(IK3_HELMET, 17, 21);
	DropKind(IK3_SUIT, 17, 21);
	DropKind(IK3_GAUNTLET, 17, 21);
	DropKind(IK3_BOOTS, 17, 21);
	DropKind(IK3_SHIELD, 17, 21);
	DropKind(IK3_BOW, 17, 21);
	DropKind(IK3_YOYO, 17, 21);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_GOLDENWING, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam
                        
                        Evade 10            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_BANG4
{
	Maxitem = 5;
	DropGold(218, 316);
	DropItem(II_WEA_SWO_ZIRKAN, 83320, 0, 1);
	DropItem(II_WEA_CHEE_PAPANG, 83320, 0, 1);
	DropItem(II_WEA_WAN_DAZZLE, 83320, 0, 1);
	DropItem(II_WEA_STA_PAPANEW, 83320, 0, 1);
	DropItem(II_WEA_KNU_PRENIL, 83320, 0, 1);
	DropItem(II_WEA_AXE_CREST, 83320, 0, 1);
	DropItem(II_GEN_JEW_NEC_HPNECKLACE03, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_DEXRING01, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_STARING01, 4166000, 0, 1);

	DropKind(IK3_SWD, 17, 24);
	DropKind(IK3_AXE, 17, 24);
	DropKind(IK3_CHEERSTICK, 17, 24);
	DropKind(IK3_KNUCKLEHAMMER, 17, 24);
	DropKind(IK3_WAND, 17, 24);
	DropKind(IK3_STAFF, 17, 24);
	DropKind(IK3_HELMET, 17, 24);
	DropKind(IK3_SUIT, 17, 24);
	DropKind(IK3_GAUNTLET, 17, 24);
	DropKind(IK3_BOOTS, 17, 24);
	DropKind(IK3_SHIELD, 17, 24);
	DropKind(IK3_BOW, 17, 24);
	DropKind(IK3_YOYO, 17, 24);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_GOLDENWING, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_GOLDENWING, 1000000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_BARBECUE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_STRAWBERRYSHAKE, 600000001, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	SetRunAway( 10, MI_BANG1, 2 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_WAGSAAC1
{
	Maxitem = 2;
	DropGold(30, 44);
	DropKind(IK3_SWD, 19, 23);
	DropKind(IK3_AXE, 19, 23);
	DropKind(IK3_CHEERSTICK, 19, 23);
	DropKind(IK3_KNUCKLEHAMMER, 19, 23);
	DropKind(IK3_WAND, 19, 23);
	DropKind(IK3_STAFF, 19, 23);
	DropKind(IK3_SUIT, 19, 23);
	DropKind(IK3_GAUNTLET, 19, 23);
	DropKind(IK3_SHIELD, 19, 23);
	DropKind(IK3_BOW, 19, 23);
	DropKind(IK3_YOYO, 19, 23);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_BLUEHONEY, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 20 cunning sam
                        keeprangeattack 6
            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_WAGSAAC2
{
	Maxitem = 2;
	DropGold(30, 44);
	DropKind(IK3_HELMET, 19, 22);
	DropKind(IK3_GAUNTLET, 19, 22);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1	
	DropItem(II_GEN_GEM_GEM_BLUEHONEY, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_WAGSAAC3
{
	Maxitem = 2;
	DropGold(30, 44);
	DropKind(IK3_SWD, 19, 23);
	DropKind(IK3_AXE, 19, 23);
	DropKind(IK3_CHEERSTICK, 19, 23);
	DropKind(IK3_KNUCKLEHAMMER, 19, 23);
	DropKind(IK3_WAND, 19, 23);
	DropKind(IK3_STAFF, 19, 23);
	DropKind(IK3_HELMET, 19, 23);
	DropKind(IK3_SUIT, 19, 23);
	DropKind(IK3_GAUNTLET, 19, 23);
	DropKind(IK3_BOOTS, 19, 23);
	DropKind(IK3_SHIELD, 19, 23);
	DropKind(IK3_BOW, 19, 23);
	DropKind(IK3_YOYO, 19, 23);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_BLUEHONEY, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                        keeprangeattack 6
            
                    }
		#move
		    {
			loot d 4
		    }	
   	}               
}
MI_WAGSAAC4
{
	Maxitem = 5;
	DropGold(224, 324);
	DropItem(II_GEN_JEW_NEC_MPNECKLACE03, 4166000, 0, 1);

	DropKind(IK3_SWD, 19, 26);
	DropKind(IK3_AXE, 19, 26);
	DropKind(IK3_CHEERSTICK, 19, 26);
	DropKind(IK3_KNUCKLEHAMMER, 19, 26);
	DropKind(IK3_WAND, 19, 26);
	DropKind(IK3_STAFF, 19, 26);
	DropKind(IK3_HELMET, 19, 26);
	DropKind(IK3_SUIT, 19, 26);
	DropKind(IK3_GAUNTLET, 19, 26);
	DropKind(IK3_BOOTS, 19, 26);
	DropKind(IK3_SHIELD, 19, 26);
	DropKind(IK3_BOW, 19, 26);
	DropKind(IK3_YOYO, 19, 26);
	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_BLUEHONEY, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_BLUEHONEY, 1000000000, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	SetRunAway( 10, 0, 1 );
	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        
                        rangeattack 10            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_MIA1
{
	Maxitem = 2;
	DropGold(31, 45);
	DropKind(IK3_SWD, 21, 25);
	DropKind(IK3_AXE, 21, 25);
	DropKind(IK3_CHEERSTICK, 21, 25);
	DropKind(IK3_KNUCKLEHAMMER, 21, 25);
	DropKind(IK3_WAND, 21, 25);
	DropKind(IK3_STAFF, 21, 25);
	DropKind(IK3_SUIT, 21, 25);
	DropKind(IK3_GAUNTLET, 21, 25);
	DropKind(IK3_SHIELD, 21, 25);
	DropKind(IK3_BOW, 21, 25);
	DropKind(IK3_YOYO, 21, 25);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_MIADOLL, 300000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        Berserk 50 1.2            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_MIA2
{
	Maxitem = 2;
	DropGold(31, 45);
	DropKind(IK3_HELMET, 21, 24);
	DropKind(IK3_GAUNTLET, 21, 24);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1
	DropItem(II_GEN_GEM_GEM_MIADOLL, 200000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 30 cunning sam 
                                  
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_MIA3
{
	Maxitem = 2;
	DropGold(32, 46);
	DropKind(IK3_SWD, 21, 25);
	DropKind(IK3_AXE, 21, 25);
	DropKind(IK3_CHEERSTICK, 21, 25);
	DropKind(IK3_KNUCKLEHAMMER, 21, 25);
	DropKind(IK3_WAND, 21, 25);
	DropKind(IK3_STAFF, 21, 25);
	DropKind(IK3_HELMET, 21, 25);
	DropKind(IK3_SUIT, 21, 25);
	DropKind(IK3_GAUNTLET, 21, 25);
	DropKind(IK3_BOOTS, 21, 25);
	DropKind(IK3_SHIELD, 21, 25);
	DropKind(IK3_BOW, 21, 25);
	DropKind(IK3_YOYO, 21, 25);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 
	DropItem(II_GEN_GEM_GEM_MIADOLL, 200000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam
                        
                        Berserk 5 1.2            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_MIA4
{
	Maxitem = 5;
	DropGold(229, 332);

	DropItem(II_GEN_JEW_NEC_FPNECKLACE03, 4166000, 0, 1);
	
	DropKind(IK3_SWD, 21, 28);
	DropKind(IK3_AXE, 21, 28);
	DropKind(IK3_CHEERSTICK, 21, 28);
	DropKind(IK3_KNUCKLEHAMMER, 21, 28);
	DropKind(IK3_WAND, 21, 28);
	DropKind(IK3_STAFF, 21, 28);
	DropKind(IK3_HELMET, 21, 28);
	DropKind(IK3_SUIT, 21, 28);
	DropKind(IK3_GAUNTLET, 21, 28);
	DropKind(IK3_BOOTS, 21, 28);
	DropKind(IK3_SHIELD, 21, 28);
	DropKind(IK3_BOW, 21, 28);
	DropKind(IK3_YOYO, 21, 28);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_MIADOLL, 200000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_MIADOLL, 200000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        
                        berserk 30 1.2
			Evade 10            
                    }
		#move
		    { 
			loot d 5
		    }	
   	}               
}
MI_MRPUMPKIN1
{
	Maxitem = 2;
	DropGold(32, 46);
	DropKind(IK3_SWD, 23, 27);
	DropKind(IK3_AXE, 23, 27);
	DropKind(IK3_CHEERSTICK, 23, 27);
	DropKind(IK3_KNUCKLEHAMMER, 23, 27);
	DropKind(IK3_WAND, 23, 27);
	DropKind(IK3_STAFF, 23, 27);
	DropKind(IK3_SUIT, 23, 27);
	DropKind(IK3_GAUNTLET, 23, 27);
	DropKind(IK3_SHIELD, 23, 27);
	DropKind(IK3_BOW, 23, 27);
	DropKind(IK3_YOYO, 23, 27);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_FURIOUSMATCH, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_MRPUMPKIN2
{
	Maxitem = 2;
	DropGold(32, 46);
	DropKind(IK3_HELMET, 23, 26);
	DropKind(IK3_GAUNTLET, 23, 26);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_FURIOUSMATCH, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			
			Keeprangeattack 8 
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_MRPUMPKIN3
{
	Maxitem = 2;
	DropGold(32, 47);
	DropKind(IK3_SWD, 23, 27);
	DropKind(IK3_AXE, 23, 27);
	DropKind(IK3_CHEERSTICK, 23, 27);
	DropKind(IK3_KNUCKLEHAMMER, 23, 27);
	DropKind(IK3_WAND, 23, 27);
	DropKind(IK3_STAFF, 23, 27);
	DropKind(IK3_HELMET, 23, 27);
	DropKind(IK3_SUIT, 23, 27);
	DropKind(IK3_GAUNTLET, 23, 27);
	DropKind(IK3_BOOTS, 23, 27);
	DropKind(IK3_SHIELD, 23, 27);
	DropKind(IK3_BOW, 23, 27);
	DropKind(IK3_YOYO, 23, 27);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_FURIOUSMATCH, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_MRPUMPKIN4
{
	Maxitem = 5;
	DropGold(240, 349);
	DropKind(IK3_SWD, 23, 30);
	DropKind(IK3_AXE, 23, 30);
	DropKind(IK3_CHEERSTICK, 23, 30);
	DropKind(IK3_KNUCKLEHAMMER, 23, 30);
	DropKind(IK3_WAND, 23, 30);
	DropKind(IK3_STAFF, 23, 30);
	DropKind(IK3_HELMET, 23, 30);
	DropKind(IK3_SUIT, 23, 30);
	DropKind(IK3_GAUNTLET, 23, 30);
	DropKind(IK3_BOOTS, 23, 30);
	DropKind(IK3_SHIELD, 23, 30);
	DropKind(IK3_BOW, 23, 30);
	DropKind(IK3_YOYO, 23, 30);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%
	DropItem(II_GEN_GEM_GEM_FURIOUSMATCH, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_FURIOUSMATCH, 1000000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;
	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			loot d 2
		    }	
   	}               
}
MI_REDMANTIS1
{
	Maxitem = 2;
	DropGold(32, 47);
	DropKind(IK3_SWD, 25, 29);
	DropKind(IK3_AXE, 25, 29);
	DropKind(IK3_CHEERSTICK, 25, 29);
	DropKind(IK3_KNUCKLEHAMMER, 25, 29);
	DropKind(IK3_WAND, 25, 29);
	DropKind(IK3_STAFF, 25, 29);
	DropKind(IK3_SUIT, 25, 29);
	DropKind(IK3_GAUNTLET, 25, 29);
	DropKind(IK3_SHIELD, 25, 29);
	DropKind(IK3_BOW, 25, 29);
	DropKind(IK3_YOYO, 25, 29);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_CARDRIN, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 20 
                        Berserk 30 1.4            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_REDMANTIS2
{
	Maxitem = 2;
	DropGold(32, 47);
	DropItem(II_ARM_ARM_SHI_HEAVY, 83320, 0, 1);
	DropKind(IK3_HELMET, 25, 28);
	DropKind(IK3_GAUNTLET, 25, 28);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_CARDRIN, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_REDMANTIS3
{
	Maxitem = 2;
	DropGold(33, 48);
	DropKind(IK3_SWD, 25, 29);
	DropKind(IK3_AXE, 25, 29);
	DropKind(IK3_CHEERSTICK, 25, 29);
	DropKind(IK3_KNUCKLEHAMMER, 25, 29);
	DropKind(IK3_WAND, 25, 29);
	DropKind(IK3_STAFF, 25, 29);
	DropKind(IK3_HELMET, 25, 29);
	DropKind(IK3_SUIT, 25, 29);
	DropKind(IK3_GAUNTLET, 25, 29);
	DropKind(IK3_BOOTS, 25, 29);
	DropKind(IK3_SHIELD, 25, 29);
	DropKind(IK3_BOW, 25, 29);
	DropKind(IK3_YOYO, 25, 29);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1
	DropItem(II_GEN_GEM_GEM_CARDRIN, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50 cunning sam
                                    
                    }
		#move
		    {
			loot d 4
		    }	
   	}               
}
MI_REDMANTIS4
{
	Maxitem = 5;
	DropGold(246, 357);

	DropItem(II_GEN_JEW_RIN_STRRING02, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING02, 4166000, 0, 1);

	DropKind(IK3_SWD, 25, 32);
	DropKind(IK3_AXE, 25, 32);
	DropKind(IK3_CHEERSTICK, 25, 32);
	DropKind(IK3_KNUCKLEHAMMER, 25, 32);
	DropKind(IK3_WAND, 25, 32);
	DropKind(IK3_STAFF, 25, 32);
	DropKind(IK3_HELMET, 25, 32);
	DropKind(IK3_SUIT, 25, 32);
	DropKind(IK3_GAUNTLET, 25, 32);
	DropKind(IK3_BOOTS, 25, 32);
	DropKind(IK3_SHIELD, 25, 32);
	DropKind(IK3_BOW, 25, 32);
	DropKind(IK3_YOYO, 25, 32);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%	
	DropItem(II_GEN_GEM_GEM_CARDRIN, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_CARDRIN, 1000000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                                                 
                        Berserk 10 1.2            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_JACKTHEHAMMER1
{
	Maxitem = 2;
	DropGold(34, 49);

	DropKind(IK3_SWD, 27, 31);
	DropKind(IK3_AXE, 27, 31);
	DropKind(IK3_CHEERSTICK, 27, 31);
	DropKind(IK3_KNUCKLEHAMMER, 27, 31);
	DropKind(IK3_WAND, 27, 31);
	DropKind(IK3_STAFF, 27, 31);
	DropKind(IK3_SUIT, 27, 31);
	DropKind(IK3_GAUNTLET, 27, 31);
	DropKind(IK3_SHIELD, 27, 31);
	DropKind(IK3_BOW, 27, 31);
	DropKind(IK3_YOYO, 27, 31);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 
	DropItem(II_GEN_GEM_GEM_HAMMARBLE, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 30  
                        evade 10            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_JACKTHEHAMMER2
{
	Maxitem = 2;
	DropGold(34, 49);

	DropKind(IK3_HELMET, 27, 30);
	DropKind(IK3_GAUNTLET, 27, 30);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_HAMMARBLE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;
	


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Keeprangeattack 8 
                        evade 20            
                    }
		#move
		    {
			loot d 4
		    }	
   	}               
}
MI_JACKTHEHAMMER3
{
	Maxitem = 2;
	DropGold(34, 49);

	DropKind(IK3_SWD, 27, 31);
	DropKind(IK3_AXE, 27, 31);
	DropKind(IK3_CHEERSTICK, 27, 31);
	DropKind(IK3_KNUCKLEHAMMER, 27, 31);
	DropKind(IK3_WAND, 27, 31);
	DropKind(IK3_STAFF, 27, 31);
	DropKind(IK3_HELMET, 27, 31);
	DropKind(IK3_SUIT, 27, 31);
	DropKind(IK3_GAUNTLET, 27, 31);
	DropKind(IK3_BOOTS, 27, 31);
	DropKind(IK3_SHIELD, 27, 31);
	DropKind(IK3_BOW, 27, 31);
	DropKind(IK3_YOYO, 27, 31);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_HAMMARBLE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_JACKTHEHAMMER4
{
	Maxitem = 5;
	DropGold(252, 365);

	DropItem(II_GEN_JEW_NEC_HPNECKLACE04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_DEXRING02, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_STARING02, 4166000, 0, 1);

	DropKind(IK3_SWD, 27, 34);
	DropKind(IK3_AXE, 27, 34);
	DropKind(IK3_CHEERSTICK, 27, 34);
	DropKind(IK3_KNUCKLEHAMMER, 27, 34);
	DropKind(IK3_WAND, 27, 34);
	DropKind(IK3_STAFF, 27, 34);
	DropKind(IK3_HELMET, 27, 34);
	DropKind(IK3_SUIT, 27, 34);
	DropKind(IK3_GAUNTLET, 27, 34);
	DropKind(IK3_BOOTS, 27, 34);
	DropKind(IK3_SHIELD, 27, 34);
	DropKind(IK3_BOW, 27, 34);
	DropKind(IK3_YOYO, 27, 34);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%
	

	DropItem(II_GEN_GEM_GEM_HAMMARBLE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_HAMMARBLE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}

MI_GIGGLEBOX1
{
	Maxitem = 2;
	DropGold(35, 51);

	DropKind(IK3_SWD, 29, 33);
	DropKind(IK3_AXE, 29, 33);
	DropKind(IK3_CHEERSTICK, 29, 33);
	DropKind(IK3_KNUCKLEHAMMER, 29, 33);
	DropKind(IK3_WAND, 29, 33);
	DropKind(IK3_STAFF, 29, 33);
	DropKind(IK3_SUIT, 29, 33);
	DropKind(IK3_GAUNTLET, 29, 33);
	DropKind(IK3_SHIELD, 29, 33);
	DropKind(IK3_BOW, 29, 33);
	DropKind(IK3_YOYO, 29, 33);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_GIGGLANDE, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 30 cunning sam 
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_GIGGLEBOX2
{
	Maxitem = 2;
	DropGold(35, 51);

	DropKind(IK3_HELMET, 29, 32);
	DropKind(IK3_GAUNTLET, 29, 32);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_GIGGLANDE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50 
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_GIGGLEBOX3
{
	Maxitem = 2;
	DropGold(36, 52);

	DropKind(IK3_SWD, 29, 33);
	DropKind(IK3_AXE, 29, 33);
	DropKind(IK3_CHEERSTICK, 29, 33);
	DropKind(IK3_KNUCKLEHAMMER, 29, 33);
	DropKind(IK3_WAND, 29, 33);
	DropKind(IK3_STAFF, 29, 33);
	DropKind(IK3_HELMET, 29, 33);
	DropKind(IK3_SUIT, 29, 33);
	DropKind(IK3_GAUNTLET, 29, 33);
	DropKind(IK3_BOOTS, 29, 33);
	DropKind(IK3_SHIELD, 29, 33);
	DropKind(IK3_BOW, 29, 33);
	DropKind(IK3_YOYO, 29, 33);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_GIGGLANDE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                                    
                    }
		#move
		    {

		    }
	}
			
	               

}
MI_GIGGLEBOX4
{
	Maxitem = 4;
	DropGold(263, 381);

	DropItem(II_GEN_JEW_NEC_MPNECKLACE04, 4166000, 0, 1);


	DropKind(IK3_SWD, 29, 36);
	DropKind(IK3_AXE, 29, 36);
	DropKind(IK3_CHEERSTICK, 29, 36);
	DropKind(IK3_KNUCKLEHAMMER, 29, 36);
	DropKind(IK3_WAND, 29, 36);
	DropKind(IK3_STAFF, 29, 36);
	DropKind(IK3_HELMET, 29, 36);
	DropKind(IK3_SUIT, 29, 36);
	DropKind(IK3_GAUNTLET, 29, 36);
	DropKind(IK3_BOOTS, 29, 36);
	DropKind(IK3_SHIELD, 29, 36);
	DropKind(IK3_BOW, 29, 36);
	DropKind(IK3_YOYO, 29, 36);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%	


	DropItem(II_GEN_GEM_GEM_GIGGLANDE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_GIGGLANDE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	
	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_ROCKMUSCLE1
{
	Maxitem = 2;
	DropGold(36, 52);
	DropKind(IK3_SWD, 31, 35);
	DropKind(IK3_AXE, 31, 35);
	DropKind(IK3_CHEERSTICK, 31, 35);
	DropKind(IK3_KNUCKLEHAMMER, 31, 35);
	DropKind(IK3_WAND, 31, 35);
	DropKind(IK3_STAFF, 31, 35);
	DropKind(IK3_SUIT, 31, 35);
	DropKind(IK3_GAUNTLET, 31, 35);
	DropKind(IK3_SHIELD, 31, 35);
	DropKind(IK3_BOW, 31, 35);
	DropKind(IK3_YOYO, 31, 35);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 	

	DropItem(II_GEN_GEM_GEM_MOONSTONE, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50 
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_ROCKMUSCLE2
{
	Maxitem = 2;
	DropGold(36, 52);
	DropKind(IK3_HELMET, 31, 34);
	DropKind(IK3_GAUNTLET, 31, 34);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_MOONSTONE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	
	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 30 cunning hi 
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_ROCKMUSCLE3
{
	Maxitem = 2;
	DropGold(36, 53);
	DropKind(IK3_SWD, 31, 35);
	DropKind(IK3_AXE, 31, 35);
	DropKind(IK3_CHEERSTICK, 31, 35);
	DropKind(IK3_KNUCKLEHAMMER, 31, 35);
	DropKind(IK3_WAND, 31, 35);
	DropKind(IK3_STAFF, 31, 35);
	DropKind(IK3_HELMET, 31, 35);
	DropKind(IK3_SUIT, 31, 35);
	DropKind(IK3_GAUNTLET, 31, 35);
	DropKind(IK3_BOOTS, 31, 35);
	DropKind(IK3_SHIELD, 31, 35);
	DropKind(IK3_BOW, 31, 35);
	DropKind(IK3_YOYO, 31, 35);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 	

	DropItem(II_GEN_GEM_GEM_MOONSTONE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                        berserk 20 1.4            
                    }
		#move
		    {
			loot d 4
		    }	
   	}               
}
MI_ROCKMUSCLE4
{
	Maxitem = 5;
	DropGold(268, 389);

	DropItem(II_GEN_JEW_NEC_FPNECKLACE04, 4166000, 0, 1);

	DropKind(IK3_SWD, 31, 38);
	DropKind(IK3_AXE, 31, 38);
	DropKind(IK3_CHEERSTICK, 31, 38);
	DropKind(IK3_KNUCKLEHAMMER, 31, 38);
	DropKind(IK3_WAND, 31, 38);
	DropKind(IK3_STAFF, 31, 38);
	DropKind(IK3_HELMET, 31, 38);
	DropKind(IK3_SUIT, 31, 38);
	DropKind(IK3_GAUNTLET, 31, 38);
	DropKind(IK3_BOOTS, 31, 38);
	DropKind(IK3_SHIELD, 31, 38);
	DropKind(IK3_BOW, 31, 38);
	DropKind(IK3_YOYO, 31, 38);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%	


	DropItem(II_GEN_GEM_GEM_MOONSTONE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_MOONSTONE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        
                                    
                    }
		#move
		    {
			loot d 3
             	    }
	}	               

}

MI_HOBO1
{
	Maxitem = 2;
	DropGold(37, 54);

	DropKind(IK3_SWD, 33, 37);
	DropKind(IK3_AXE, 33, 37);
	DropKind(IK3_CHEERSTICK, 33, 37);
	DropKind(IK3_KNUCKLEHAMMER, 33, 37);
	DropKind(IK3_WAND, 33, 37);
	DropKind(IK3_STAFF, 33, 37);
	DropKind(IK3_SUIT, 33, 37);
	DropKind(IK3_GAUNTLET, 33, 37);
	DropKind(IK3_SHIELD, 33, 37);
	DropKind(IK3_BOW, 33, 37);
	DropKind(IK3_YOYO, 33, 37);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1	

	DropItem(II_GEN_GEM_GEM_BOBAND, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 20 cunning sam 
                        rangeattack 10
			Evade 20            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_HOBO2
{
	Maxitem = 2;
	DropGold(37, 54);

	DropKind(IK3_HELMET, 33, 36);
	DropKind(IK3_GAUNTLET, 33, 36);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_BOBAND, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	
	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Keeprangeattack 8
                        evade 10
			           
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_HOBO3
{
	Maxitem = 2;
	DropGold(37, 54);

	DropKind(IK3_SWD, 33, 37);
	DropKind(IK3_AXE, 33, 37);
	DropKind(IK3_CHEERSTICK, 33, 37);
	DropKind(IK3_KNUCKLEHAMMER, 33, 37);
	DropKind(IK3_WAND, 33, 37);
	DropKind(IK3_STAFF, 33, 37);
	DropKind(IK3_HELMET, 33, 37);
	DropKind(IK3_SUIT, 33, 37);
	DropKind(IK3_GAUNTLET, 33, 37);
	DropKind(IK3_BOOTS, 33, 37);
	DropKind(IK3_SHIELD, 33, 37);
	DropKind(IK3_BOW, 33, 37);
	DropKind(IK3_YOYO, 33, 37);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1
	DropItem(II_GEN_GEM_GEM_BOBAND, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack
                        
                        Berserk 30 1.4            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_HOBO4
{
	Maxitem = 4;
	DropGold(280, 406);

	DropKind(IK3_SWD, 33, 40);
	DropKind(IK3_AXE, 33, 40);
	DropKind(IK3_CHEERSTICK, 33, 40);
	DropKind(IK3_KNUCKLEHAMMER, 33, 40);
	DropKind(IK3_WAND, 33, 40);
	DropKind(IK3_STAFF, 33, 40);
	DropKind(IK3_HELMET, 33, 40);
	DropKind(IK3_SUIT, 33, 40);
	DropKind(IK3_GAUNTLET, 33, 40);
	DropKind(IK3_BOOTS, 33, 40);
	DropKind(IK3_SHIELD, 33, 40);
	DropKind(IK3_BOW, 33, 40);
	DropKind(IK3_YOYO, 33, 40);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%


	DropItem(II_GEN_GEM_GEM_BOBAND, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_BOBAND, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			loot d 4
		    }	
   	}               
}

MI_DUMBBULL1
{
	Maxitem = 2;
	DropGold(38, 55);

	DropKind(IK3_SWD, 35, 36);
	DropKind(IK3_AXE, 35, 36);
	DropKind(IK3_CHEERSTICK, 35, 36);
	DropKind(IK3_KNUCKLEHAMMER, 35, 36);
	DropKind(IK3_WAND, 35, 36);
	DropKind(IK3_STAFF, 35, 36);
	DropKind(IK3_SUIT, 35, 36);
	DropKind(IK3_GAUNTLET, 35, 36);
	DropKind(IK3_SHIELD, 35, 36);
	DropKind(IK3_BOW, 35, 36);
	DropKind(IK3_YOYO, 35, 36);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_DUMBLING, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	
	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 10 cunning sam 
                        berserk 20 1.2            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}
MI_DUMBBULL2
{
	Maxitem = 2;
	DropGold(38, 55);

	DropKind(IK3_HELMET, 35, 38);
	DropKind(IK3_GAUNTLET, 35, 38);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1
	
	DropItem(II_GEN_GEM_GEM_DUMBLING, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	
	
	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_DUMBBULL3
{
	Maxitem = 2;
	DropGold(39, 56);

	DropKind(IK3_SWD, 35, 39);
	DropKind(IK3_AXE, 35, 39);
	DropKind(IK3_CHEERSTICK, 35, 39);
	DropKind(IK3_KNUCKLEHAMMER, 35, 39);
	DropKind(IK3_WAND, 35, 39);
	DropKind(IK3_STAFF, 35, 39);
	DropKind(IK3_HELMET, 35, 39);
	DropKind(IK3_SUIT, 35, 39);
	DropKind(IK3_GAUNTLET, 35, 39);
	DropKind(IK3_BOOTS, 35, 39);
	DropKind(IK3_SHIELD, 35, 39);
	DropKind(IK3_BOW, 35, 39);
	DropKind(IK3_YOYO, 35, 39);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_DUMBLING, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_DUMBBULL4
{
	Maxitem = 4;
	DropGold(285, 414);

	DropItem(II_GEN_JEW_RIN_STRRING03, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING03, 4166000, 0, 1);

	DropKind(IK3_SWD, 35, 42);
	DropKind(IK3_AXE, 35, 42);
	DropKind(IK3_CHEERSTICK, 35, 42);
	DropKind(IK3_KNUCKLEHAMMER, 35, 42);
	DropKind(IK3_WAND, 35, 42);
	DropKind(IK3_STAFF, 35, 42);
	DropKind(IK3_HELMET, 35, 42);
	DropKind(IK3_SUIT, 35, 42);
	DropKind(IK3_GAUNTLET, 35, 42);
	DropKind(IK3_BOOTS, 35, 42);
	DropKind(IK3_SHIELD, 35, 42);
	DropKind(IK3_BOW, 35, 42);
	DropKind(IK3_YOYO, 35, 42);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%


	DropItem(II_GEN_GEM_GEM_DUMBLING, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_DUMBLING, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}     
}
MI_TOTEMIA1
{
	Maxitem = 2;
	DropGold(40, 58);

	DropKind(IK3_SWD, 37, 39);
	DropKind(IK3_AXE, 37, 39);
	DropKind(IK3_CHEERSTICK, 37, 39);
	DropKind(IK3_KNUCKLEHAMMER, 37, 39);
	DropKind(IK3_WAND, 37, 39);
	DropKind(IK3_STAFF, 37, 39);
	DropKind(IK3_SUIT, 37, 39);
	DropKind(IK3_GAUNTLET, 37, 39);
	DropKind(IK3_SHIELD, 37, 39);
	DropKind(IK3_BOW, 37, 39);
	DropKind(IK3_YOYO, 37, 39);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_KALIN, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 20 cunning sam 
                                    
                    }
		#move
		    {
			loot d 2
		    }	
   	}               
}
MI_TOTEMIA2
{
	Maxitem = 2;
	DropGold(40, 58);

	DropKind(IK3_HELMET, 37, 40);
	DropKind(IK3_GAUNTLET, 37, 40);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_KALIN, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 20 cunning hi
                        Berserk 20 1.4            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_TOTEMIA3
{
	Maxitem = 2;
	DropGold(40, 58);

	DropKind(IK3_SWD, 37, 41);
	DropKind(IK3_AXE, 37, 41);
	DropKind(IK3_CHEERSTICK, 37, 41);
	DropKind(IK3_KNUCKLEHAMMER, 37, 41);
	DropKind(IK3_WAND, 37, 41);
	DropKind(IK3_STAFF, 37, 41);
	DropKind(IK3_HELMET, 37, 41);
	DropKind(IK3_SUIT, 37, 41);
	DropKind(IK3_GAUNTLET, 37, 41);
	DropKind(IK3_BOOTS, 37, 41);
	DropKind(IK3_SHIELD, 37, 41);
	DropKind(IK3_BOW, 37, 41);
	DropKind(IK3_YOYO, 37, 41);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_KALIN, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_TOTEMIA4
{
	Maxitem = 4;
	DropGold(296, 430);

	DropItem(II_GEN_JEW_NEC_HPNECKLACE05, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_DEXRING03, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_STARING03, 4166000, 0, 1);

	DropKind(IK3_SWD, 37, 44);
	DropKind(IK3_AXE, 37, 44);
	DropKind(IK3_CHEERSTICK, 37, 44);
	DropKind(IK3_KNUCKLEHAMMER, 37, 44);
	DropKind(IK3_WAND, 37, 44);
	DropKind(IK3_STAFF, 37, 44);
	DropKind(IK3_HELMET, 37, 44);
	DropKind(IK3_SUIT, 37, 44);
	DropKind(IK3_GAUNTLET, 37, 44);
	DropKind(IK3_BOOTS, 37, 44);
	DropKind(IK3_SHIELD, 37, 44);
	DropKind(IK3_BOW, 37, 44);
	DropKind(IK3_YOYO, 37, 44);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%	


	DropItem(II_GEN_GEM_GEM_KALIN, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_KALIN, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_CARDPUPPET1
{
	Maxitem = 2;
	DropGold(40, 59);
	DropKind(IK3_SWD, 39, 43);
	DropKind(IK3_AXE, 39, 43);
	DropKind(IK3_CHEERSTICK, 39, 43);
	DropKind(IK3_KNUCKLEHAMMER, 39, 43);
	DropKind(IK3_WAND, 39, 43);
	DropKind(IK3_STAFF, 39, 43);
	DropKind(IK3_SUIT, 39, 43);
	DropKind(IK3_GAUNTLET, 39, 43);
	DropKind(IK3_SHIELD, 39, 43);
	DropKind(IK3_BOW, 39, 43);
	DropKind(IK3_YOYO, 39, 43);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1	

	DropItem(II_GEN_GEM_GEM_CLOCKHEART, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_CARDPUPPET2
{
	Maxitem = 2;
	DropGold(40, 59);
	DropItem(II_ARM_ARM_SHI_ANCIENT, 83320, 0, 1);
	DropKind(IK3_HELMET, 39, 42);
	DropKind(IK3_GAUNTLET, 39, 42);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1	

	DropItem(II_GEN_GEM_GEM_CLOCKHEART, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Keeprangeattack 8 
                        Evade 20            
                    }
		#move
		    {
			loot d 2
		    }	
   	}               
}
MI_CARDPUPPET3
{
	Maxitem = 2;
	DropGold(41, 60);
	DropKind(IK3_SWD, 39, 43);
	DropKind(IK3_AXE, 39, 43);
	DropKind(IK3_CHEERSTICK, 39, 43);
	DropKind(IK3_KNUCKLEHAMMER, 39, 43);
	DropKind(IK3_WAND, 39, 43);
	DropKind(IK3_STAFF, 39, 43);
	DropKind(IK3_HELMET, 39, 43);
	DropKind(IK3_SUIT, 39, 43);
	DropKind(IK3_GAUNTLET, 39, 43);
	DropKind(IK3_BOOTS, 39, 43);
	DropKind(IK3_SHIELD, 39, 43);
	DropKind(IK3_BOW, 39, 43);
	DropKind(IK3_YOYO, 39, 43);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1	

	DropItem(II_GEN_GEM_GEM_CLOCKHEART, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                        Evade 10            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_CARDPUPPET4
{
	Maxitem = 5;
	DropGold(302, 438);
	DropItem(II_WEA_SWO_FLAM, 83320, 0, 1);
	DropItem(II_WEA_CHEE_BAREM, 83320, 0, 1);
	DropItem(II_WEA_WAN_FIRE, 83320, 0, 1);
	DropItem(II_WEA_STA_FLAM, 83320, 0, 1);
	DropItem(II_WEA_KNU_PAIPOL, 83320, 0, 1);
	DropItem(II_WEA_AXE_DRAKHAN, 83320, 0, 1);
	DropItem(II_GEN_JEW_NEC_MPNECKLACE05, 4166000, 0, 1);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%

	DropKind(IK3_SWD, 39, 46);
	DropKind(IK3_AXE, 39, 46);
	DropKind(IK3_CHEERSTICK, 39, 46);
	DropKind(IK3_KNUCKLEHAMMER, 39, 46);
	DropKind(IK3_WAND, 39, 46);
	DropKind(IK3_STAFF, 39, 46);
	DropKind(IK3_HELMET, 39, 46);
	DropKind(IK3_SUIT, 39, 46);
	DropKind(IK3_GAUNTLET, 39, 46);
	DropKind(IK3_BOOTS, 39, 46);
	DropKind(IK3_SHIELD, 39, 46);
	DropKind(IK3_BOW, 39, 46);
	DropKind(IK3_YOYO, 39, 46);

	DropItem(II_GEN_GEM_GEM_CLOCKHEART, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_CLOCKHEART, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_TOMBSTONEBEARER1
{
	Maxitem = 2;
	DropGold(42, 61);
	DropKind(IK3_SWD, 41, 45);
	DropKind(IK3_AXE, 41, 45);
	DropKind(IK3_CHEERSTICK, 41, 45);
	DropKind(IK3_KNUCKLEHAMMER, 41, 45);
	DropKind(IK3_WAND, 41, 45);
	DropKind(IK3_STAFF, 41, 45);
	DropKind(IK3_SUIT, 41, 45);
	DropKind(IK3_GAUNTLET, 41, 45);
	DropKind(IK3_SHIELD, 41, 45);
	DropKind(IK3_BOW, 41, 45);
	DropKind(IK3_YOYO, 41, 45);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 	

	DropItem(II_GEN_GEM_GEM_TOMBMARBLE, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                                    
                    }
		#move
		    {
			loot d 4
		    }	
   	}               
}
MI_TOMBSTONEBEARER2
{
	Maxitem = 2;
	DropGold(42, 61);
	DropKind(IK3_HELMET, 41, 44);
	DropKind(IK3_GAUNTLET, 41, 44);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_TOMBMARBLE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        berserk 20 1.5            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_TOMBSTONEBEARER3
{
	Maxitem = 2;
	DropGold(42, 61);
	DropKind(IK3_SWD, 41, 45);
	DropKind(IK3_AXE, 41, 45);
	DropKind(IK3_CHEERSTICK, 41, 45);
	DropKind(IK3_KNUCKLEHAMMER, 41, 45);
	DropKind(IK3_WAND, 41, 45);
	DropKind(IK3_STAFF, 41, 45);
	DropKind(IK3_HELMET, 41, 45);
	DropKind(IK3_SUIT, 41, 45);
	DropKind(IK3_GAUNTLET, 41, 45);
	DropKind(IK3_BOOTS, 41, 45);
	DropKind(IK3_SHIELD, 41, 45);
	DropKind(IK3_BOW, 41, 45);
	DropKind(IK3_YOYO, 41, 45);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 
	DropItem(II_GEN_GEM_GEM_TOMBMARBLE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_TOMBSTONEBEARER4
{
	Maxitem = 5;
	DropGold(313, 454);

	DropItem(II_GEN_JEW_NEC_FPNECKLACE05, 4166000, 0, 1);

	DropKind(IK3_SWD, 41, 48);
	DropKind(IK3_AXE, 41, 48);
	DropKind(IK3_CHEERSTICK, 41, 48);
	DropKind(IK3_KNUCKLEHAMMER, 41, 48);
	DropKind(IK3_WAND, 41, 48);
	DropKind(IK3_STAFF, 41, 48);
	DropKind(IK3_HELMET, 41, 48);
	DropKind(IK3_SUIT, 41, 48);
	DropKind(IK3_GAUNTLET, 41, 48);
	DropKind(IK3_BOOTS, 41, 48);
	DropKind(IK3_SHIELD, 41, 48);
	DropKind(IK3_BOW, 41, 48);
	DropKind(IK3_YOYO, 41, 48);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_TOMBMARBLE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_TOMBMARBLE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                        berserk 20 1.2            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_BASQUE1
{
	Maxitem = 2;
	DropGold(43, 62);
	DropItem(II_ARM_ARM_SHI_AVALON, 83320, 0, 1);
	DropKind(IK3_SWD, 43, 47);
	DropKind(IK3_AXE, 43, 47);
	DropKind(IK3_CHEERSTICK, 43, 47);
	DropKind(IK3_KNUCKLEHAMMER, 43, 47);
	DropKind(IK3_WAND, 43, 47);
	DropKind(IK3_STAFF, 43, 47);
	DropKind(IK3_SUIT, 43, 47);
	DropKind(IK3_GAUNTLET, 43, 47);
	DropKind(IK3_SHIELD, 43, 47);
	DropKind(IK3_BOW, 43, 47);
	DropKind(IK3_YOYO, 43, 47);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_GOLDENFIST, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50 
                        keeprangeattack 6            
                    }
		#move
		    {
			loot d 4
		    }	
   	}               
}
MI_BASQUE2
{
	Maxitem = 2;
	DropGold(43, 62);
	DropKind(IK3_HELMET, 43, 46);
	DropKind(IK3_GAUNTLET, 43, 46);

		
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_GOLDENFIST, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Berserk 20 1.3 
                        keeprangeattack 7            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_BASQUE3
{
	Maxitem = 2;
	DropGold(44, 63);
	DropKind(IK3_SWD, 43, 47);
	DropKind(IK3_AXE, 43, 47);
	DropKind(IK3_CHEERSTICK, 43, 47);
	DropKind(IK3_KNUCKLEHAMMER, 43, 47);
	DropKind(IK3_WAND, 43, 47);
	DropKind(IK3_STAFF, 43, 47);
	DropKind(IK3_HELMET, 43, 47);
	DropKind(IK3_SUIT, 43, 47);
	DropKind(IK3_GAUNTLET, 43, 47);
	DropKind(IK3_BOOTS, 43, 47);
	DropKind(IK3_SHIELD, 43, 47);
	DropKind(IK3_BOW, 43, 47);
	DropKind(IK3_YOYO, 43, 47);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1	


	DropItem(II_GEN_GEM_GEM_GOLDENFIST, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50
                        
                        Rangeattack 6
			evade 30
            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_BASQUE4
{
	Maxitem = 5;
	DropGold(324, 470);
	DropKind(IK3_SWD, 43, 50);
	DropKind(IK3_AXE, 43, 50);
	DropKind(IK3_CHEERSTICK, 43, 50);
	DropKind(IK3_KNUCKLEHAMMER, 43, 50);
	DropKind(IK3_WAND, 43, 50);
	DropKind(IK3_STAFF, 43, 50);
	DropKind(IK3_HELMET, 43, 50);
	DropKind(IK3_SUIT, 43, 50);
	DropKind(IK3_GAUNTLET, 43, 50);
	DropKind(IK3_BOOTS, 43, 50);
	DropKind(IK3_SHIELD, 43, 50);
	DropKind(IK3_BOW, 43, 50);
	DropKind(IK3_YOYO, 43, 50);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%	


	DropItem(II_GEN_GEM_GEM_GOLDENFIST, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_GOLDENFIST, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        
                        rangeattack 10            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}

MI_PRANKSTER1
{
	Maxitem = 2;
	DropGold(44, 64);
	DropKind(IK3_SWD, 45, 49);
	DropKind(IK3_AXE, 45, 49);
	DropKind(IK3_CHEERSTICK, 45, 49);
	DropKind(IK3_KNUCKLEHAMMER, 45, 49);
	DropKind(IK3_WAND, 45, 49);
	DropKind(IK3_STAFF, 45, 49);
	DropKind(IK3_SUIT, 45, 49);
	DropKind(IK3_GAUNTLET, 45, 49);
	DropKind(IK3_SHIELD, 45, 49);
	DropKind(IK3_BOW, 43, 49);
	DropKind(IK3_YOYO, 43, 49);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1	


	DropItem(II_GEN_GEM_GEM_ORBRIN, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_PRANKSTER2
{
	Maxitem = 2;
	DropGold(44, 64);
	DropKind(IK3_HELMET, 45, 48);
	DropKind(IK3_GAUNTLET, 45, 48);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_ORBRIN, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;
	


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low 
                        Berserk 20 1.3            
                    }
		#move
		    {
			loot d 2
		    }	
   	}               
}
MI_PRANKSTER3
{
	Maxitem = 2;
	DropGold(45, 66);
	DropKind(IK3_SWD, 45, 49);
	DropKind(IK3_AXE, 45, 49);
	DropKind(IK3_CHEERSTICK, 45, 49);
	DropKind(IK3_KNUCKLEHAMMER, 45, 49);
	DropKind(IK3_WAND, 45, 49);
	DropKind(IK3_STAFF, 45, 49);
	DropKind(IK3_HELMET, 45, 49);
	DropKind(IK3_SUIT, 45, 49);
	DropKind(IK3_GAUNTLET, 45, 49);
	DropKind(IK3_BOOTS, 45, 49);
	DropKind(IK3_SHIELD, 45, 49);
	DropKind(IK3_BOW, 43, 49);
	DropKind(IK3_YOYO, 43, 49);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1	


	DropItem(II_GEN_GEM_GEM_ORBRIN, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_PRANKSTER4
{
	Maxitem = 5;
	DropGold(330, 479);
	DropItem(II_WEA_SWO_SIBAK, 83320, 0, 1);
	DropItem(II_WEA_CHEE_SEPHY, 83320, 0, 1);
	DropItem(II_WEA_WAN_ZYME, 83320, 0, 1);
	DropItem(II_WEA_STA_LEAFGALE, 83320, 0, 1);
	DropItem(II_WEA_KNU_GIGATON, 83320, 0, 1);
	DropItem(II_WEA_AXE_CRAWLER, 83320, 0, 1);
	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%

	DropKind(IK3_SWD, 45, 52);
	DropKind(IK3_AXE, 45, 52);
	DropKind(IK3_CHEERSTICK, 45, 52);
	DropKind(IK3_KNUCKLEHAMMER, 45, 52);
	DropKind(IK3_WAND, 45, 52);
	DropKind(IK3_STAFF, 45, 52);
	DropKind(IK3_HELMET, 45, 52);
	DropKind(IK3_SUIT, 45, 52);
	DropKind(IK3_GAUNTLET, 45, 52);
	DropKind(IK3_BOOTS, 45, 52);
	DropKind(IK3_SHIELD, 45, 52);
	DropKind(IK3_BOW, 45, 52);
	DropKind(IK3_YOYO, 45, 52);

	DropItem(II_GEN_GEM_GEM_ORBRIN, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_ORBRIN, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500, 110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}

MI_WHEELEM1
{
	Maxitem = 2;
	DropGold(46, 67);
	DropKind(IK3_SWD, 47, 51);
	DropKind(IK3_AXE, 47, 51);
	DropKind(IK3_CHEERSTICK, 47, 51);
	DropKind(IK3_KNUCKLEHAMMER, 47, 51);
	DropKind(IK3_WAND, 47, 51);
	DropKind(IK3_STAFF, 47, 51);
	DropKind(IK3_SUIT, 47, 51);
	DropKind(IK3_GAUNTLET, 47, 51);
	DropKind(IK3_SHIELD, 47, 51);
	DropKind(IK3_BOW, 47, 51);
	DropKind(IK3_YOYO, 47, 51);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_GOLDENCUP, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        evade 10            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_WHEELEM2
{
	Maxitem = 2;
	DropGold(46, 67);
	DropKind(IK3_HELMET, 47, 50);
	DropKind(IK3_GAUNTLET, 47, 50);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_GOLDENCUP, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50 
                        berserk 30 1.2            
                    }
		#move
		    {
			loot d 4
		    }	
   	}               
}
MI_WHEELEM3
{
	Maxitem = 2;
	DropGold(46, 67);
	DropKind(IK3_SWD, 47, 51);
	DropKind(IK3_AXE, 47, 51);
	DropKind(IK3_CHEERSTICK, 47, 51);
	DropKind(IK3_KNUCKLEHAMMER, 47, 51);
	DropKind(IK3_WAND, 47, 51);
	DropKind(IK3_STAFF, 47, 51);
	DropKind(IK3_HELMET, 47, 51);
	DropKind(IK3_SUIT, 47, 51);
	DropKind(IK3_GAUNTLET, 47, 51);
	DropKind(IK3_BOOTS, 47, 51);
	DropKind(IK3_SHIELD, 47, 51);
	DropKind(IK3_BOW, 47, 51);
	DropKind(IK3_YOYO, 47, 51);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_GOLDENCUP, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;
	


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_WHEELEM4
{
	Maxitem = 5;
	DropGold(341, 495);

	DropItem(II_GEN_JEW_RIN_DEXRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_STARING04, 4166000, 0, 1);

	DropItem(II_WEA_SWO_KARMEL, 83320, 0, 1);
	DropItem(II_WEA_CHEE_BOSL, 83320, 0, 1);
	DropItem(II_WEA_WAN_SAINT, 83320, 0, 1);
	DropItem(II_WEA_STA_VENHILL, 83320, 0, 1);
	DropItem(II_WEA_KNU_APPEL, 83320, 0, 1);
	DropItem(II_WEA_AXE_FRENETIC, 83320, 0, 1);

	DropKind(IK3_SWD, 47, 54);
	DropKind(IK3_AXE, 47, 54);
	DropKind(IK3_CHEERSTICK, 47, 54);
	DropKind(IK3_KNUCKLEHAMMER, 47, 54);
	DropKind(IK3_WAND, 47, 54);
	DropKind(IK3_STAFF, 47, 54);
	DropKind(IK3_HELMET, 47, 54);
	DropKind(IK3_SUIT, 47, 54);
	DropKind(IK3_GAUNTLET, 47, 54);
	DropKind(IK3_BOOTS, 47, 54);
	DropKind(IK3_SHIELD, 47, 54);
	DropKind(IK3_BOW, 47, 54);
	DropKind(IK3_YOYO, 47, 54);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%


	DropItem(II_GEN_GEM_GEM_GOLDENCUP, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_GOLDENCUP, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SAUSAGECASSEROLE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                        Berserk 20 1.3            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}


MI_LEYENA1
{
	Maxitem = 2;
	DropGold(47, 68);
	DropKind(IK3_SWD, 49, 53);
	DropKind(IK3_AXE, 49, 53);
	DropKind(IK3_CHEERSTICK, 49, 53);
	DropKind(IK3_KNUCKLEHAMMER, 49, 53);
	DropKind(IK3_WAND, 49, 53);
	DropKind(IK3_STAFF, 49, 53);
	DropKind(IK3_SUIT, 49, 53);
	DropKind(IK3_GAUNTLET, 49, 53);
	DropKind(IK3_SHIELD, 49, 53);
	DropKind(IK3_BOW, 49, 53);
	DropKind(IK3_YOYO, 49, 53);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1


	DropItem(II_GEN_GEM_GEM_TOMA, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        berserk 30 1.2
			Evade 10            
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_LEYENA2
{
	Maxitem = 2;
	DropGold(47, 68);
	DropKind(IK3_HELMET, 49, 52);
	DropKind(IK3_GAUNTLET, 49, 52);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_TOMA, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Keeprangeattack 8 
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_LEYENA3
{
	Maxitem = 2;
	DropGold(48, 69);
	DropKind(IK3_SWD, 49, 53);
	DropKind(IK3_AXE, 49, 53);
	DropKind(IK3_CHEERSTICK, 49, 53);
	DropKind(IK3_KNUCKLEHAMMER, 49, 53);
	DropKind(IK3_WAND, 49, 53);
	DropKind(IK3_STAFF, 49, 53);
	DropKind(IK3_HELMET, 49, 53);
	DropKind(IK3_SUIT, 49, 53);
	DropKind(IK3_GAUNTLET, 49, 53);
	DropKind(IK3_BOOTS, 49, 53);
	DropKind(IK3_SHIELD, 49, 53);
	DropKind(IK3_BOW, 49, 53);
	DropKind(IK3_YOYO, 49, 53);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_TOMA, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_LEYENA4
{
	Maxitem = 5;
	DropGold(352, 511);

	DropItem(II_GEN_JEW_NEC_HPNECKLACE06, 4166000, 0, 1);

	DropItem(II_WEA_SWO_SPARKLING, 83320, 0, 1);
	DropItem(II_WEA_CHEE_HYPER, 83320, 0, 1);
	DropItem(II_WEA_WAN_RUNE, 83320, 0, 1);
	DropItem(II_WEA_STA_SEGE, 83320, 0, 1);
	DropItem(II_WEA_KNU_ZIKMOON, 83320, 0, 1);
	DropItem(II_WEA_AXE_CRITIN, 83320, 0, 1);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%

	DropKind(IK3_SWD, 49, 56);
	DropKind(IK3_AXE, 49, 56);
	DropKind(IK3_CHEERSTICK, 49, 56);
	DropKind(IK3_KNUCKLEHAMMER, 49, 56);
	DropKind(IK3_WAND, 49, 56);
	DropKind(IK3_STAFF, 49, 56);
	DropKind(IK3_HELMET, 49, 56);
	DropKind(IK3_SUIT, 49, 56);
	DropKind(IK3_GAUNTLET, 49, 56);
	DropKind(IK3_BOOTS, 49, 56);
	DropKind(IK3_SHIELD, 49, 56);
	DropKind(IK3_BOW, 49, 56);
	DropKind(IK3_YOYO, 49, 56);

	DropItem(II_GEN_GEM_GEM_TOMA, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_TOMA, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 8;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_LEYENA3
			recovery 10 40 100 m  
                          
                                    
                    }
		#move
		    { 
			loot d 3
		    }	
   	}               

}

MI_STEAMWALKER1
{
	Maxitem = 2;
	DropGold(48, 70);
	DropKind(IK3_SWD, 51, 55);
	DropKind(IK3_AXE, 51, 55);
	DropKind(IK3_CHEERSTICK, 51, 55);
	DropKind(IK3_KNUCKLEHAMMER, 51, 55);
	DropKind(IK3_WAND, 51, 55);
	DropKind(IK3_STAFF, 51, 55);
	DropKind(IK3_SUIT, 51, 55);
	DropKind(IK3_GAUNTLET, 51, 55);
	DropKind(IK3_SHIELD, 51, 55);
	DropKind(IK3_BOW, 51, 55);
	DropKind(IK3_YOYO, 51, 55);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_STEAMTEAR, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                        evade 30            
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}
MI_STEAMWALKER2
{
	Maxitem = 2;
	DropGold(48, 70);
	DropKind(IK3_HELMET, 51, 54);
	DropKind(IK3_GAUNTLET, 51, 54);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_STEAMTEAR, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50 
                        Berserk 30 1.2            
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_STEAMWALKER3
{
	Maxitem = 2;
	DropGold(49, 71);
	DropKind(IK3_SWD, 51, 55);
	DropKind(IK3_AXE, 51, 55);
	DropKind(IK3_CHEERSTICK, 51, 55);
	DropKind(IK3_KNUCKLEHAMMER, 51, 55);
	DropKind(IK3_WAND, 51, 55);
	DropKind(IK3_STAFF, 51, 55);
	DropKind(IK3_HELMET, 51, 55);
	DropKind(IK3_SUIT, 51, 55);
	DropKind(IK3_GAUNTLET, 51, 55);
	DropKind(IK3_BOOTS, 51, 55);
	DropKind(IK3_SHIELD, 51, 55);
	DropKind(IK3_BOW, 51, 55);
	DropKind(IK3_YOYO, 51, 55);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_STEAMTEAR, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}
MI_STEAMWALKER4
{
	Maxitem = 5;
	DropGold(364, 527);
	DropItem(II_WEA_SWO_STRAD, 83320, 0, 1);
	DropItem(II_WEA_CHEE_DAIN, 83320, 0, 1);
	DropItem(II_WEA_WAN_PENY , 83320, 0, 1);
	DropItem(II_WEA_STA_PINSI, 83320, 0, 1);
	DropItem(II_WEA_KNU_SALAMANDER, 83320, 0, 1);
	DropItem(II_WEA_AXE_CANINE, 83320, 0, 1);
	DropItem(II_GEN_JEW_NEC_MPNECKLACE06, 4166000, 0, 1);

	DropKind(IK3_SWD, 51, 58);
	DropKind(IK3_AXE, 51, 58);
	DropKind(IK3_CHEERSTICK, 51, 58);
	DropKind(IK3_KNUCKLEHAMMER, 51, 58);
	DropKind(IK3_WAND, 51, 58);
	DropKind(IK3_STAFF, 51, 58);
	DropKind(IK3_HELMET, 51, 58);
	DropKind(IK3_SUIT, 51, 58);
	DropKind(IK3_GAUNTLET, 51, 58);
	DropKind(IK3_BOOTS, 51, 58);
	DropKind(IK3_SHIELD, 51, 58);
	DropKind(IK3_BOW, 51, 58);
	DropKind(IK3_YOYO, 51, 58);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%	


	DropItem(II_GEN_GEM_GEM_STEAMTEAR, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_STEAMTEAR, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_STEAMWALKER3
			recovery 10 40 100 m 
                          
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}


MI_STEELKNIGHT1
{
	Maxitem = 2;
	DropGold(50, 73);

	DropKind(IK3_SWD, 53, 57);
	DropKind(IK3_AXE, 53, 57);
	DropKind(IK3_CHEERSTICK, 53, 57);
	DropKind(IK3_KNUCKLEHAMMER, 53, 57);
	DropKind(IK3_WAND, 53, 57);
	DropKind(IK3_STAFF, 53, 57);
	DropKind(IK3_SUIT, 53, 57);
	DropKind(IK3_GAUNTLET, 53, 57);
	DropKind(IK3_SHIELD, 53, 57);
	DropKind(IK3_BOW, 53, 57);
	DropKind(IK3_YOYO, 53, 57);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_KNIGHTLER, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}
MI_STEELKNIGHT2
{
	Maxitem = 2;
	DropGold(50, 73);

	DropKind(IK3_HELMET, 53, 56);
	DropKind(IK3_GAUNTLET, 53, 56);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_KNIGHTLER, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60 
                        Keeprangeattack 10            
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_STEELKNIGHT3
{
	Maxitem = 2;
	DropGold(51, 74);

	DropKind(IK3_SWD, 53, 57);
	DropKind(IK3_AXE, 53, 57);
	DropKind(IK3_CHEERSTICK, 53, 57);
	DropKind(IK3_KNUCKLEHAMMER, 53, 57);
	DropKind(IK3_WAND, 53, 57);
	DropKind(IK3_STAFF, 53, 57);
	DropKind(IK3_HELMET, 53, 57);
	DropKind(IK3_SUIT, 53, 57);
	DropKind(IK3_GAUNTLET, 53, 57);
	DropKind(IK3_BOOTS, 53, 57);
	DropKind(IK3_SHIELD, 53, 57);
	DropKind(IK3_BOW, 53, 57);
	DropKind(IK3_YOYO, 53, 57);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_KNIGHTLER, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_STEELKNIGHT4
{
	Maxitem = 5;
	DropGold(375, 544);

	DropItem(II_GEN_JEW_NEC_FPNECKLACE06, 4166000, 0, 1);

	DropKind(IK3_SWD, 53, 60);
	DropKind(IK3_AXE, 53, 60);
	DropKind(IK3_CHEERSTICK, 53, 60);
	DropKind(IK3_KNUCKLEHAMMER, 53, 60);
	DropKind(IK3_WAND, 53, 60);
	DropKind(IK3_STAFF, 53, 60);
	DropKind(IK3_HELMET, 53, 60);
	DropKind(IK3_SUIT, 53, 60);
	DropKind(IK3_GAUNTLET, 53, 60);
	DropKind(IK3_BOOTS, 53, 60);
	DropKind(IK3_SHIELD, 53, 60);
	DropKind(IK3_BOW, 53, 60);
	DropKind(IK3_YOYO, 53, 60);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_KNIGHTLER, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_KNIGHTLER, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_STEELKNIGHT3
			recovery 10 40 100 m 
                          
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_NUTTYWHEEL1
{
	Maxitem = 2;
	DropGold(52, 75);

	DropKind(IK3_SWD, 55, 59);
	DropKind(IK3_AXE, 55, 59);
	DropKind(IK3_CHEERSTICK, 55, 59);
	DropKind(IK3_KNUCKLEHAMMER, 55, 59);
	DropKind(IK3_WAND, 55, 59);
	DropKind(IK3_STAFF, 55, 59);
	DropKind(IK3_SUIT, 55, 59);
	DropKind(IK3_GAUNTLET, 55, 59);
	DropKind(IK3_SHIELD, 55, 59);
	DropKind(IK3_BOW, 55, 59);
	DropKind(IK3_YOYO, 55, 59);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_WHEESHOE, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 80 
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}
MI_NUTTYWHEEL2
{
	Maxitem = 2;
	DropGold(52, 75);

	DropKind(IK3_HELMET, 55, 58);
	DropKind(IK3_GAUNTLET, 55, 58);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_WHEESHOE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Keeprangeattack 6 
                                    
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_NUTTYWHEEL3
{
	Maxitem = 2;
	DropGold(52, 76);

	DropKind(IK3_SWD, 55, 59);
	DropKind(IK3_AXE, 55, 59);
	DropKind(IK3_CHEERSTICK, 55, 59);
	DropKind(IK3_KNUCKLEHAMMER, 55, 59);
	DropKind(IK3_WAND, 55, 59);
	DropKind(IK3_STAFF, 55, 59);
	DropKind(IK3_HELMET, 55, 59);
	DropKind(IK3_SUIT, 55, 59);
	DropKind(IK3_GAUNTLET, 55, 59);
	DropKind(IK3_BOOTS, 55, 59);
	DropKind(IK3_SHIELD, 55, 59);
	DropKind(IK3_BOW, 55, 59);
	DropKind(IK3_YOYO, 55, 59);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_WHEESHOE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_NUTTYWHEEL4
{
	Maxitem = 5;
	DropGold(386, 560);

	DropItem(II_GEN_JEW_RIN_STRRING05, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING05, 4166000, 0, 1);

	DropKind(IK3_SWD, 55, 62);
	DropKind(IK3_AXE, 55, 62);
	DropKind(IK3_CHEERSTICK, 55, 62);
	DropKind(IK3_KNUCKLEHAMMER, 55, 62);
	DropKind(IK3_WAND, 55, 62);
	DropKind(IK3_STAFF, 55, 62);
	DropKind(IK3_HELMET, 55, 62);
	DropKind(IK3_SUIT, 55, 62);
	DropKind(IK3_GAUNTLET, 55, 62);
	DropKind(IK3_BOOTS, 55, 62);
	DropKind(IK3_SHIELD, 55, 62);
	DropKind(IK3_BOW, 55, 62);
	DropKind(IK3_YOYO, 55, 62);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_WHEESHOE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_WHEESHOE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_NUTTYWHEEL3
			recovery 10 40 100 m            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_DRILLER1
{
	Maxitem = 2;
	DropGold(53, 77);
	DropKind(IK3_SWD, 57, 61);
	DropKind(IK3_AXE, 57, 61);
	DropKind(IK3_CHEERSTICK, 57, 61);
	DropKind(IK3_KNUCKLEHAMMER, 57, 61);
	DropKind(IK3_WAND, 57, 61);
	DropKind(IK3_STAFF, 57, 61);
	DropKind(IK3_SUIT, 57, 61);
	DropKind(IK3_GAUNTLET, 57, 61);
	DropKind(IK3_SHIELD, 57, 61);
	DropKind(IK3_BOW, 57, 61);
	DropKind(IK3_YOYO, 57, 61);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_DROIL, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                                    
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_DRILLER2
{
	Maxitem = 2;
	DropGold(53, 77);
	DropKind(IK3_SWD, 57, 61);
	DropKind(IK3_AXE, 57, 61);
	DropKind(IK3_CHEERSTICK, 57, 61);
	DropKind(IK3_KNUCKLEHAMMER, 57, 61);
	DropKind(IK3_WAND, 57, 61);
	DropKind(IK3_STAFF, 57, 61);
	DropKind(IK3_SUIT, 57, 61);
	DropKind(IK3_GAUNTLET, 57, 61);
	DropKind(IK3_SHIELD, 57, 61);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_DROIL, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack
			keeprangeattack 7  
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}
MI_DRILLER3
{
	Maxitem = 2;
	DropGold(54, 78);
	DropKind(IK3_SWD, 57, 61);
	DropKind(IK3_AXE, 57, 61);
	DropKind(IK3_CHEERSTICK, 57, 61);
	DropKind(IK3_KNUCKLEHAMMER, 57, 61);
	DropKind(IK3_WAND, 57, 61);
	DropKind(IK3_STAFF, 57, 61);
	DropKind(IK3_HELMET, 57, 61);
	DropKind(IK3_SUIT, 57, 61);
	DropKind(IK3_GAUNTLET, 57, 61);
	DropKind(IK3_BOOTS, 57, 61);
	DropKind(IK3_SHIELD, 57, 61);
	DropKind(IK3_BOW, 57, 61);
	DropKind(IK3_YOYO, 57, 61);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_DROIL, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}
MI_DRILLER4
{
	Maxitem = 5;
	DropGold(397, 576);
	DropItem(II_GEN_JEW_RIN_DEXRING05, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_STARING05, 4166000, 0, 1);

	DropKind(IK3_SWD, 57, 64);
	DropKind(IK3_AXE, 57, 64);
	DropKind(IK3_CHEERSTICK, 57, 64);
	DropKind(IK3_KNUCKLEHAMMER, 57, 64);
	DropKind(IK3_WAND, 57, 64);
	DropKind(IK3_STAFF, 57, 64);
	DropKind(IK3_HELMET, 57, 64);
	DropKind(IK3_SUIT, 57, 64);
	DropKind(IK3_GAUNTLET, 57, 64);
	DropKind(IK3_BOOTS, 57, 64);
	DropKind(IK3_SHIELD, 57, 64);
	DropKind(IK3_BOW, 57, 64);
	DropKind(IK3_YOYO, 57, 64);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_DROIL, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_DROIL, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);



	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_DRILLER3
			recovery 10 50 100 m 
                        
                                    
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}

MI_VOLT1
{
	Maxitem = 2;
	DropGold(55, 80);
	DropKind(IK3_SWD, 59, 63);
	DropKind(IK3_AXE, 59, 63);
	DropKind(IK3_CHEERSTICK, 59, 63);
	DropKind(IK3_KNUCKLEHAMMER, 59, 63);
	DropKind(IK3_WAND, 59, 63);
	DropKind(IK3_STAFF, 59, 63);
	DropKind(IK3_SUIT, 59, 63);
	DropKind(IK3_GAUNTLET, 59, 63);
	DropKind(IK3_SHIELD, 59, 63);
	DropKind(IK3_BOW, 59, 63);
	DropKind(IK3_YOYO, 59, 63);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_AMPERE, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        
			evade 20            
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_VOLT2
{
	Maxitem = 2;
	DropGold(55, 80);
	DropKind(IK3_HELMET, 59, 62);
	DropKind(IK3_GAUNTLET, 59, 62);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 


	DropItem(II_GEN_GEM_GEM_AMPERE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 70 cunning low
			berserk 20 1.2 
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}
MI_VOLT3
{
	Maxitem = 2;
	DropGold(56, 81);
	DropKind(IK3_SWD, 59, 63);
	DropKind(IK3_AXE, 59, 63);
	DropKind(IK3_CHEERSTICK, 59, 63);
	DropKind(IK3_KNUCKLEHAMMER, 59, 63);
	DropKind(IK3_WAND, 59, 63);
	DropKind(IK3_STAFF, 59, 63);
	DropKind(IK3_HELMET, 59, 63);
	DropKind(IK3_SUIT, 59, 63);
	DropKind(IK3_GAUNTLET, 59, 63);
	DropKind(IK3_BOOTS, 59, 63);
	DropKind(IK3_SHIELD, 59, 63);
	DropKind(IK3_BOW, 59, 63);
	DropKind(IK3_YOYO, 59, 63);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_AMPERE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}
MI_VOLT4
{
	Maxitem = 5;
	DropGold(408, 592);
	DropKind(IK3_SWD, 59, 66);
	DropKind(IK3_AXE, 59, 66);
	DropKind(IK3_CHEERSTICK, 59, 66);
	DropKind(IK3_KNUCKLEHAMMER, 59, 66);
	DropKind(IK3_WAND, 59, 66);
	DropKind(IK3_STAFF, 59, 66);
	DropKind(IK3_HELMET, 59, 66);
	DropKind(IK3_SUIT, 59, 66);
	DropKind(IK3_GAUNTLET, 59, 66);
	DropKind(IK3_BOOTS, 59, 66);
	DropKind(IK3_SHIELD, 59, 66);
	DropKind(IK3_BOW, 59, 66);
	DropKind(IK3_YOYO, 59, 66);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_AMPERE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_AMPERE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);



	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_VOLT3
			recovery 10 50 100 m  
                                    
                    }
		#move
		    {
			
		    }	
   	}               

}


MI_ELDERGUARD1
{
	Maxitem = 2;
	DropGold(56, 82);
	DropKind(IK3_SWD, 61, 65);
	DropKind(IK3_AXE, 61, 65);
	DropKind(IK3_CHEERSTICK, 61, 65);
	DropKind(IK3_KNUCKLEHAMMER, 61, 65);
	DropKind(IK3_WAND, 61, 65);
	DropKind(IK3_STAFF, 61, 65);
	DropKind(IK3_SUIT, 61, 65);
	DropKind(IK3_GAUNTLET, 61, 65);
	DropKind(IK3_SHIELD, 61, 65);
	DropKind(IK3_BOW, 61, 65);
	DropKind(IK3_YOYO, 61, 65);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1


	DropItem(II_GEN_GEM_GEM_GUARDIEYE, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}
MI_ELDERGUARD2
{
	Maxitem = 2;
	DropGold(56, 82);
	DropKind(IK3_HELMET, 61, 64);
	DropKind(IK3_GAUNTLET, 61, 64);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1
	
	DropItem(II_GEN_GEM_GEM_GUARDIEYE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			attack
			 
                                    
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_ELDERGUARD3
{
	Maxitem = 2;
	DropGold(57, 83);
	DropKind(IK3_SWD, 61, 65);
	DropKind(IK3_AXE, 61, 65);
	DropKind(IK3_CHEERSTICK, 61, 65);
	DropKind(IK3_KNUCKLEHAMMER, 61, 65);
	DropKind(IK3_WAND, 61, 65);
	DropKind(IK3_STAFF, 61, 65);
	DropKind(IK3_HELMET, 61, 65);
	DropKind(IK3_SUIT, 61, 65);
	DropKind(IK3_GAUNTLET, 61, 65);
	DropKind(IK3_BOOTS, 61, 65);
	DropKind(IK3_SHIELD, 61, 65);
	DropKind(IK3_BOW, 61, 65);
	DropKind(IK3_YOYO, 61, 65);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 

	DropItem(II_GEN_GEM_GEM_GUARDIEYE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);



	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        
                        berserk 20 1.25            
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_ELDERGUARD4
{
	Maxitem = 5;
	DropGold(420, 609);
	DropKind(IK3_SWD, 61, 68);
	DropKind(IK3_AXE, 61, 68);
	DropKind(IK3_CHEERSTICK, 61, 68);
	DropKind(IK3_KNUCKLEHAMMER, 61, 68);
	DropKind(IK3_WAND, 61, 68);
	DropKind(IK3_STAFF, 61, 68);
	DropKind(IK3_HELMET, 61, 68);
	DropKind(IK3_SUIT, 61, 68);
	DropKind(IK3_GAUNTLET, 61, 68);
	DropKind(IK3_BOOTS, 61, 68);
	DropKind(IK3_SHIELD, 61, 68);
	DropKind(IK3_BOW, 61, 68);
	DropKind(IK3_YOYO, 61, 68);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_GUARDIEYE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_GUARDIEYE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);


	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_ELDERGUARD3
			recovery 10 50 100 m 
                          
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_GARBAGEPIDER1
{
	Maxitem = 2;
	DropGold(58, 84);

	DropKind(IK3_SWD, 63, 67);
	DropKind(IK3_AXE, 63, 67);
	DropKind(IK3_CHEERSTICK, 63, 67);
	DropKind(IK3_KNUCKLEHAMMER, 63, 67);
	DropKind(IK3_WAND, 63, 67);
	DropKind(IK3_STAFF, 63, 67);
	DropKind(IK3_SUIT, 63, 67);
	DropKind(IK3_GAUNTLET, 63, 67);
	DropKind(IK3_SHIELD, 63, 67);
	DropKind(IK3_BOW, 63, 67);
	DropKind(IK3_YOYO, 63, 67);	

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_GARBAGETON, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50 cunning sam
			berserk 20 1.15 
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}
MI_GARBAGEPIDER2
{
	Maxitem = 2;
	DropGold(58, 84);

	DropKind(IK3_HELMET, 63, 66);
	DropKind(IK3_GAUNTLET, 63, 66);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 

	DropItem(II_GEN_GEM_GEM_GARBAGETON, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			attack 
                        evade 20            
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}
MI_GARBAGEPIDER3
{
	Maxitem = 2;
	DropGold(59, 85);

	DropKind(IK3_SWD, 63, 67);
	DropKind(IK3_AXE, 63, 67);
	DropKind(IK3_CHEERSTICK, 63, 67);
	DropKind(IK3_KNUCKLEHAMMER, 63, 67);
	DropKind(IK3_WAND, 63, 67);
	DropKind(IK3_STAFF, 63, 67);
	DropKind(IK3_HELMET, 63, 67);
	DropKind(IK3_SUIT, 63, 67);
	DropKind(IK3_GAUNTLET, 63, 67);
	DropKind(IK3_BOOTS, 63, 67);
	DropKind(IK3_SHIELD, 63, 67);
	DropKind(IK3_BOW, 63, 67);
	DropKind(IK3_YOYO, 63, 67);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_GARBAGETON, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50
                                    
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_GARBAGEPIDER4
{
	Maxitem = 5;
	DropGold(436, 633);

	DropKind(IK3_SWD, 63, 70);
	DropKind(IK3_AXE, 63, 70);
	DropKind(IK3_CHEERSTICK, 63, 70);
	DropKind(IK3_KNUCKLEHAMMER, 63, 70);
	DropKind(IK3_WAND, 63, 70);
	DropKind(IK3_STAFF, 63, 70);
	DropKind(IK3_HELMET, 63, 70);
	DropKind(IK3_SUIT, 63, 70);
	DropKind(IK3_GAUNTLET, 63, 70);
	DropKind(IK3_BOOTS, 63, 70);
	DropKind(IK3_SHIELD, 63, 70);
	DropKind(IK3_BOW, 63, 70);
	DropKind(IK3_YOYO, 63, 70);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_GARBAGETON, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_GARBAGETON, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HODDUK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_GARBAGEPIDER3
			recovery 10 50 100 m          
                    }
		#move
		    {
			
		    }	
   	}               

}

MI_CRANEMACHINERY1
{
	Maxitem = 2;
	DropGold(60, 87);

	DropKind(IK3_SWD, 65, 69);
	DropKind(IK3_AXE, 65, 69);
	DropKind(IK3_CHEERSTICK, 65, 69);
	DropKind(IK3_KNUCKLEHAMMER, 65, 69);
	DropKind(IK3_WAND, 65, 69);
	DropKind(IK3_STAFF, 65, 69);
	DropKind(IK3_SUIT, 65, 69);
	DropKind(IK3_GAUNTLET, 65, 69);
	DropKind(IK3_SHIELD, 65, 69);
	DropKind(IK3_BOW, 65, 69);
	DropKind(IK3_YOYO, 65, 69);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_ERONIOR, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);

	
	
	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                                    
                    }
		#move
		    {
			loot d 10
		    }	
   	}               

}
MI_CRANEMACHINERY2
{
	Maxitem = 2;
	DropGold(60, 87);

	DropKind(IK3_HELMET, 65, 68);
	DropKind(IK3_GAUNTLET, 65, 68);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_ERONIOR, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			attack cunning low  
                        evade 20            
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_CRANEMACHINERY3
{
	Maxitem = 2;
	DropGold(61, 89);

	DropKind(IK3_SWD, 65, 69);
	DropKind(IK3_AXE, 65, 69);
	DropKind(IK3_CHEERSTICK, 65, 69);
	DropKind(IK3_KNUCKLEHAMMER, 65, 69);
	DropKind(IK3_WAND, 65, 69);
	DropKind(IK3_STAFF, 65, 69);
	DropKind(IK3_HELMET, 65, 71);
	DropKind(IK3_SUIT, 65, 69);
	DropKind(IK3_GAUNTLET, 65, 73);
	DropKind(IK3_BOOTS, 65, 72);
	DropKind(IK3_SHIELD, 65, 69);
	DropKind(IK3_BOW, 65, 69);
	DropKind(IK3_YOYO, 65, 69);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_ERONIOR, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        berserk 30 1.25            
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_CRANEMACHINERY4
{
	Maxitem = 5;
	DropGold(448, 649);
	DropItem(II_GEN_JEW_RIN_STRRING06, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING06, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_DEXRING06, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_STARING06, 4166000, 0, 1);

	DropKind(IK3_SWD, 65, 72);
	DropKind(IK3_AXE, 65, 72);
	DropKind(IK3_CHEERSTICK, 65, 72);
	DropKind(IK3_KNUCKLEHAMMER, 65, 72);
	DropKind(IK3_WAND, 65, 72);
	DropKind(IK3_STAFF, 65, 72);
	DropKind(IK3_HELMET, 65, 72);
	DropKind(IK3_SUIT, 65, 74);
	DropKind(IK3_GAUNTLET, 65, 72);
	DropKind(IK3_BOOTS, 65, 72);
	DropKind(IK3_SHIELD, 65, 72);
	DropKind(IK3_BOW, 65, 72);
	DropKind(IK3_YOYO, 65, 72);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_ERONIOR, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_ERONIOR, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_CRANEMACHINERY3
			recovery 10 50 100 m 
                          
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_MOTHBEE1
{
	Maxitem = 2;
	DropGold(29, 42);
	DropItem(II_GEN_JEW_EAR_ATTEARRING01, 1666400, 0, 1);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Element card1 

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}
MI_MOTHBEE2
{
	Maxitem = 2;
	DropGold(29, 42);
	DropItem(II_GEN_JEW_EAR_DEFEARRING01, 1666400, 0, 1);	

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                        berserk 30 1.25            
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_MOTHBEE3
{
	Maxitem = 2;
	DropGold(30, 44);
	DropItem(II_GEN_JEW_EAR_ATTEARRING01, 1666400, 0, 1);
	DropItem(II_GEN_JEW_EAR_DEFEARRING01, 1666400, 0, 1);	

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                                    
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_MOTHBEE4
{
	Maxitem = 2;
	DropGold(224, 324);

	DropItem(II_GEN_JEW_EAR_ATTEARRING01, 8332000, 0, 1);
	DropItem(II_GEN_JEW_EAR_DEFEARRING01, 8332000, 0, 1);	


	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                        berserk 30 1.2            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_FLBYRIGEN1
{
	Maxitem = 2;
	DropGold(41, 60);
	DropItem(II_GEN_JEW_EAR_ATTEARRING03, 1666400, 0, 1);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 70 
                                    
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_FLBYRIGEN2
{
	Maxitem = 2;
	DropGold(41, 60);
	DropItem(II_GEN_JEW_EAR_DEFEARRING03, 1666400, 0, 1);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        berserk 20 1.2            
                    }
		#move
		    {
			loot d 3
		    }	
   	}              

}
MI_FLBYRIGEN3
{
	Maxitem = 2;
	DropGold(42, 61);

	DropItem(II_GEN_JEW_EAR_ATTEARRING03, 1666400, 0, 1);
	DropItem(II_GEN_JEW_EAR_DEFEARRING03, 1666400, 0, 1);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                        evade 5            
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_FLBYRIGEN4
{
	Maxitem = 2;
	DropGold(308, 446);

	DropItem(II_GEN_JEW_EAR_ATTEARRING03, 8332000, 0, 1);
	DropItem(II_GEN_JEW_EAR_DEFEARRING03, 8332000, 0, 1);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}

MI_ROCKEPELLER1
{
	Maxitem = 2;
	DropGold(46, 67);

	DropItem(II_GEN_JEW_EAR_ATTEARRING04, 1666400, 0, 1);


	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1
	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60 
                        evade 20            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}
MI_ROCKEPELLER2
{
	Maxitem = 2;
	DropGold(46, 67);

	DropItem(II_GEN_JEW_EAR_DEFEARRING04, 1666400, 0, 1);


	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low 
                        berserk 30 1.35            
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_ROCKEPELLER3
{
	Maxitem = 2;
	DropGold(46, 67);

	DropItem(II_GEN_JEW_EAR_ATTEARRING04, 1666400, 0, 1);
	DropItem(II_GEN_JEW_EAR_DEFEARRING04, 1666400, 0, 1);


	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam
                                                          
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_ROCKEPELLER4
{
	Maxitem = 2;
	DropGold(341, 495);

	DropItem(II_GEN_JEW_EAR_ATTEARRING04, 8332000, 0, 1);
	DropItem(II_GEN_JEW_EAR_DEFEARRING04, 8332000, 0, 1);


	DropItem(II_GEN_MAT_DIE_TWELVE, 7500000, 0, 1); // Power dice5 0.25%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 15000000, 0, 1); // Element card5 0.5%
	DropItem(II_GEN_MAT_DIE_TEN, 15000000, 0, 1); // Power dice4 0.5%
	DropItem(II_GEN_MAT_ELE_MAGMA, 30000000, 0, 1); // Element card4 1%
	DropItem(II_GEN_MAT_DIE_EIGHT, 17500000, 0, 1); // Power dice3 1.25%
	DropItem(II_GEN_MAT_ELE_FLAME, 75000000, 0, 1); // Element card3 2.5%
	DropItem(II_GEN_MAT_DIE_SIX, 75000000, 0, 1); // Power dice2 2.5%
	DropItem(II_GEN_MAT_ELE_TOUCH, 150000000, 0, 1); // Element card2 5%
	DropItem(II_GEN_MAT_DIE_FOUR, 150000000, 0, 1); // Power dice1 5%
	DropItem(II_GEN_MAT_ELE_CANDLE, 300000000, 0, 1); // Element card1 10%

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_ROCKEPELLER3
			recovery 10 40 100 m             
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_MINECATCHER
{
	Maxitem = 0;
}

MI_ERONSCATCHER
{
	Maxitem = 0;
}

MI_KRASECCATCHER
{
	Maxitem = 0;
}

MI_GURUCATCHER
{
	Maxitem = 0;
}

// Syliaca
MI_SYLIACA1
{
	Maxitem = 2;
	DropGold(160, 232);

	DropKind(IK3_SWD, 67, 71);
	DropKind(IK3_AXE, 67, 71);
	DropKind(IK3_CHEERSTICK, 67, 71);
	DropKind(IK3_KNUCKLEHAMMER, 67, 71);
	DropKind(IK3_WAND, 67, 71);
	DropKind(IK3_STAFF, 67, 71);
	DropKind(IK3_SUIT, 67, 71);
	DropKind(IK3_GAUNTLET, 67, 71);
	DropKind(IK3_SHIELD, 67, 71);
	DropKind(IK3_BOW, 67, 71);
	DropKind(IK3_YOYO, 67, 71);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_SYCALE, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;
	

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 70 
                        Berserk 20 1.3            
                    }
		#move
		    {
			
		    }	
   	}               

}

MI_SYLIACA2
{
	Maxitem = 2;
	DropGold(160, 232);

	DropKind(IK3_HELMET, 67, 71);
	DropKind(IK3_GAUNTLET, 67, 71);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_SYCALE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Keeprangeattack 8
			
                                    
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}

MI_SYLIACA3
{
	Maxitem = 2;
	DropGold(160, 232);

	DropKind(IK3_SWD, 67, 71);
	DropKind(IK3_AXE, 67, 71);
	DropKind(IK3_CHEERSTICK, 67, 71);
	DropKind(IK3_KNUCKLEHAMMER, 67, 71);
	DropKind(IK3_WAND, 67, 71);
	DropKind(IK3_STAFF, 67, 71);
	DropKind(IK3_HELMET, 67, 71);
	DropKind(IK3_SUIT, 67, 71);
	DropKind(IK3_GAUNTLET, 67, 71);
	DropKind(IK3_BOOTS, 67, 71);
	DropKind(IK3_SHIELD, 67, 71);
	DropKind(IK3_BOW, 67, 71);
	DropKind(IK3_YOYO, 67, 71);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_SYCALE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                        evade 20            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_SYLIACA4
{
	Maxitem = 4;
	DropGold(592, 860);

	DropItem(II_GEN_JEW_NEC_HPNECKLACE05, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_DEXRING03, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_STARING03, 4166000, 0, 1);

	DropKind(IK3_SWD, 67, 74);
	DropKind(IK3_AXE, 67, 74);
	DropKind(IK3_CHEERSTICK, 67, 74);
	DropKind(IK3_KNUCKLEHAMMER, 67, 74);
	DropKind(IK3_WAND, 67, 74);
	DropKind(IK3_STAFF, 67, 74);
	DropKind(IK3_HELMET, 67, 74);
	DropKind(IK3_SUIT, 67, 74);
	DropKind(IK3_GAUNTLET, 67, 74);
	DropKind(IK3_BOOTS, 67, 7);
	DropKind(IK3_SHIELD, 67, 74);
	DropKind(IK3_BOW, 67, 74);
	DropKind(IK3_YOYO, 67, 74);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_SYCALE, 100000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_SYCALE, 100000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);



	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_SYLIACA3
			recovery 10 40 100 m            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}

// Greemong
MI_GREEMONG1
{
	Maxitem = 2;
	DropGold(184, 268);

	DropKind(IK3_SWD, 69, 73);
	DropKind(IK3_AXE, 69, 73);
	DropKind(IK3_CHEERSTICK, 69, 73);
	DropKind(IK3_KNUCKLEHAMMER, 69, 73);
	DropKind(IK3_WAND, 69, 73);
	DropKind(IK3_STAFF, 69, 73);
	DropKind(IK3_SUIT, 69, 73);
	DropKind(IK3_GAUNTLET, 69, 73);
	DropKind(IK3_SHIELD, 69, 73);
	DropKind(IK3_BOW, 69, 73);
	DropKind(IK3_YOYO, 69, 73);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_MONGTEAR, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 30 
                        Rangeattack 6            
                    }
		#move
		    {
			
		    }	
   	}               

}

MI_GREEMONG2
{
	Maxitem = 2;
	DropGold(184, 268);

	DropKind(IK3_SWD, 69, 73);
	DropKind(IK3_AXE, 69, 73);
	DropKind(IK3_CHEERSTICK, 69, 73);
	DropKind(IK3_KNUCKLEHAMMER, 69, 73);
	DropKind(IK3_WAND, 69, 73);
	DropKind(IK3_STAFF, 69, 73);
	DropKind(IK3_SUIT, 69, 73);
	DropKind(IK3_GAUNTLET, 69, 73);
	DropKind(IK3_SHIELD, 69, 73);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_MONGTEAR, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning hi 
                                   
                    }
		#move
		    {
			
		    }	
   	}               

}

MI_GREEMONG3
{
	Maxitem = 2;
	DropGold(184, 268);

	DropKind(IK3_SWD, 69, 73);
	DropKind(IK3_AXE, 69, 73);
	DropKind(IK3_CHEERSTICK, 69, 73);
	DropKind(IK3_KNUCKLEHAMMER, 69, 73);
	DropKind(IK3_WAND, 69, 73);
	DropKind(IK3_STAFF, 69, 73);
	DropKind(IK3_SUIT, 69, 73);
	DropKind(IK3_GAUNTLET, 69, 73);
	DropKind(IK3_SHIELD, 69, 73);
	DropKind(IK3_BOW, 69, 73);
	DropKind(IK3_YOYO, 69, 73);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_MONGTEAR, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam
                       
                        Berserk 20 1.3           
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}

MI_GREEMONG4
{
	Maxitem = 5;
	DropGold(682, 990);

	DropItem(II_GEN_JEW_RIN_DEXRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_STARING04, 4166000, 0, 1);


	DropKind(IK3_SWD, 69, 75);
	DropKind(IK3_AXE, 69, 75);
	DropKind(IK3_CHEERSTICK, 69, 75);
	DropKind(IK3_KNUCKLEHAMMER, 69, 75);
	DropKind(IK3_WAND, 69, 75);
	DropKind(IK3_STAFF, 69, 75);
	DropKind(IK3_HELMET, 69, 75);
	DropKind(IK3_SUIT, 69, 75);
	DropKind(IK3_GAUNTLET, 69, 75);
	DropKind(IK3_BOOTS, 69, 75);
	DropKind(IK3_SHIELD, 69, 75);
	DropKind(IK3_BOW, 69, 75);
	DropKind(IK3_YOYO, 69, 75);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_MONGTEAR, 100000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_MONGTEAR, 100000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_GREEMONG3
			recovery 10 40 100 m             
                    }
		#move
		    {
			
		    }	
   	}               
}

// Carrierbomb
MI_CARRIERBOMB1
{
	Maxitem = 2;
	DropGold(176, 256);
	DropKind(IK3_SWD, 71, 75);
	DropKind(IK3_AXE, 71, 75);
	DropKind(IK3_CHEERSTICK, 71, 75);
	DropKind(IK3_KNUCKLEHAMMER, 71, 75);
	DropKind(IK3_WAND, 71, 75);
	DropKind(IK3_STAFF, 71, 75);
	DropKind(IK3_SUIT, 71, 75);
	DropKind(IK3_GAUNTLET, 71, 75);
	DropKind(IK3_SHIELD, 71, 75);
	DropKind(IK3_BOW, 71, 75);
	DropKind(IK3_YOYO, 71, 75);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60 
                        berserk 20 1.2            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_CARRIERBOMB2
{
	Maxitem = 2;
	DropGold(176, 256);
	DropKind(IK3_HELMET, 71, 75);
	DropKind(IK3_GAUNTLET, 71, 75);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        keeprangeattack 5            
					
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_CARRIERBOMB3
{
	Maxitem = 2;
	DropGold(180, 264);
	DropKind(IK3_SWD, 71, 75);
	DropKind(IK3_AXE, 71, 75);
	DropKind(IK3_CHEERSTICK, 71, 75);
	DropKind(IK3_KNUCKLEHAMMER, 71, 75);
	DropKind(IK3_WAND, 71, 75);
	DropKind(IK3_STAFF, 71, 75);
	DropKind(IK3_HELMET, 71, 75);
	DropKind(IK3_SUIT, 71, 75);
	DropKind(IK3_GAUNTLET, 71, 75);
	DropKind(IK3_BOOTS, 71, 75);
	DropKind(IK3_SHIELD, 71, 75);
	DropKind(IK3_BOW, 71, 75);
	DropKind(IK3_YOYO, 71, 75);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
			recovery 10 20 100 u
                        Rangeattack 6            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_CARRIERBOMB4
{
	Maxitem = 5;
	DropGold(660, 958);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 79);
	DropKind(IK3_AXE, 73, 79);
	DropKind(IK3_CHEERSTICK, 73, 79);
	DropKind(IK3_KNUCKLEHAMMER, 73, 79);
	DropKind(IK3_WAND, 73, 79);
	DropKind(IK3_STAFF, 73, 79);
	DropKind(IK3_HELMET, 73, 79);
	DropKind(IK3_SUIT, 73, 79);
	DropKind(IK3_GAUNTLET, 73, 79);
	DropKind(IK3_BOOTS, 73, 79);
	DropKind(IK3_SHIELD, 73, 79);
	DropKind(IK3_BOW, 73, 79);
	DropKind(IK3_YOYO, 73, 79);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_CARRIERBOMB3
			recovery 10 40 100 m            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

// Risem
MI_RISEM1
{

	Maxitem = 2;
	DropGold(162, 234);
	DropKind(IK3_SWD, 57, 61);
	DropKind(IK3_AXE, 57, 61);
	DropKind(IK3_CHEERSTICK, 57, 61);
	DropKind(IK3_KNUCKLEHAMMER, 57, 61);
	DropKind(IK3_WAND, 57, 61);
	DropKind(IK3_STAFF, 57, 61);
	DropKind(IK3_SUIT, 57, 61);
	DropKind(IK3_GAUNTLET, 57, 61);
	DropKind(IK3_SHIELD, 57, 61);
	DropKind(IK3_BOW, 57, 61);
	DropKind(IK3_YOYO, 57, 61);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 


	DropItem(II_GEN_GEM_GEM_ZEMMARK, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_RISEM3, 1, TRUE);
	SetCallHelper( 100, MI_RISEM2, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60
			berserk 20 1.3 
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}

MI_RISEM2
{
	Maxitem = 2;
	DropGold(162, 234);
	DropKind(IK3_HELMET, 57, 60);
	DropKind(IK3_GAUNTLET, 57, 60);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 

	DropItem(II_GEN_GEM_GEM_ZEMMARK, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_RISEM3, 1, TRUE);
	SetCallHelper( 100, MI_RISEM1, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Keeprangeattack 8 
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_RISEM3
{
	Maxitem = 2;
	DropGold(162, 234);
	DropKind(IK3_SWD, 57, 61);
	DropKind(IK3_AXE, 57, 61);
	DropKind(IK3_CHEERSTICK, 57, 61);
	DropKind(IK3_KNUCKLEHAMMER, 57, 61);
	DropKind(IK3_WAND, 57, 61);
	DropKind(IK3_STAFF, 57, 61);
	DropKind(IK3_HELMET, 57, 61);
	DropKind(IK3_SUIT, 57, 61);
	DropKind(IK3_GAUNTLET, 57, 61);
	DropKind(IK3_BOOTS, 57, 61);
	DropKind(IK3_SHIELD, 57, 61);
	DropKind(IK3_BOW, 57, 61);
	DropKind(IK3_YOYO, 57, 61);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1  


	DropItem(II_GEN_GEM_GEM_ZEMMARK, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_RISEM1, 2, TRUE);
	SetCallHelper( 100, MI_RISEM2, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
			
                        Rangeattack 6            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_RISEM4
{

	Maxitem = 5;
	DropGold(397, 576);
	DropItem(II_GEN_JEW_RIN_DEXRING05, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_STARING05, 4166000, 0, 1);

	DropKind(IK3_SWD, 57, 64);
	DropKind(IK3_AXE, 57, 64);
	DropKind(IK3_CHEERSTICK, 57, 64);
	DropKind(IK3_KNUCKLEHAMMER, 57, 64);
	DropKind(IK3_WAND, 57, 64);
	DropKind(IK3_STAFF, 57, 64);
	DropKind(IK3_HELMET, 57, 64);
	DropKind(IK3_SUIT, 57, 64);
	DropKind(IK3_GAUNTLET, 57, 64);
	DropKind(IK3_BOOTS, 57, 64);
	DropKind(IK3_SHIELD, 57, 64);
	DropKind(IK3_BOW, 57, 64);
	DropKind(IK3_YOYO, 57, 64);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_ZEMMARK, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_ZEMMARK, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITPARFAIT, 600000001, 0, 1);

	SetCallHelper( 100, MI_RISEM3, 5, TRUE);
	SetCallHelper( 100, MI_RISEM2, 5, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_RISEM3
			recovery 10 40 100 m            
                    }
		#move
		    {
			
		    }	
   	}               
}

// Nuctuvehicle
MI_NUCTUVEHICLE1
{
	Maxitem = 2;
	DropGold(156, 228);

	DropKind(IK3_SWD, 55, 59);
	DropKind(IK3_AXE, 55, 59);
	DropKind(IK3_CHEERSTICK, 55, 59);
	DropKind(IK3_KNUCKLEHAMMER, 55, 59);
	DropKind(IK3_WAND, 55, 59);
	DropKind(IK3_STAFF, 55, 59);
	DropKind(IK3_SUIT, 55, 59);
	DropKind(IK3_GAUNTLET, 55, 59);
	DropKind(IK3_SHIELD, 55, 59);
	DropKind(IK3_BOW, 55, 59);
	DropKind(IK3_YOYO, 55, 59);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_NUCTUWHEEL, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_NUCTUVEHICLE3, 1, TRUE);
	SetCallHelper( 100, MI_NUCTUVEHICLE2, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam 
                        Rangeattack 6            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}

MI_NUCTUVEHICLE2
{
	Maxitem = 2;
	DropGold(156, 228);

	DropKind(IK3_HELMET, 55, 58);
	DropKind(IK3_GAUNTLET, 55, 58);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_NUCTUWHEEL, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_NUCTUVEHICLE1, 2, TRUE);
	SetCallHelper( 100, MI_NUCTUVEHICLE3, 1, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        berserk 30 1.3            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_NUCTUVEHICLE3
{
	Maxitem = 2;
	DropGold(156, 228);

	DropKind(IK3_SWD, 55, 59);
	DropKind(IK3_AXE, 55, 59);
	DropKind(IK3_CHEERSTICK, 55, 59);
	DropKind(IK3_KNUCKLEHAMMER, 55, 59);
	DropKind(IK3_WAND, 55, 59);
	DropKind(IK3_STAFF, 55, 59);
	DropKind(IK3_HELMET, 55, 59);
	DropKind(IK3_SUIT, 55, 59);
	DropKind(IK3_GAUNTLET, 55, 59);
	DropKind(IK3_BOOTS, 55, 59);
	DropKind(IK3_SHIELD, 55, 59);
	DropKind(IK3_BOW, 55, 59);
	DropKind(IK3_YOYO, 55, 59);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_NUCTUWHEEL, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_NUCTUVEHICLE1, 2, TRUE);
	SetCallHelper( 100, MI_NUCTUVEHICLE2, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
			
                        Rangeattack 10            
                    }
		#move
		    {
			
		    }	
   	}               

}

MI_NUCTUVEHICLE4
{
	Maxitem = 5;
	DropGold(386, 560);

	DropItem(II_GEN_JEW_RIN_STRRING05, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING05, 4166000, 0, 1);

	DropKind(IK3_SWD, 55, 62);
	DropKind(IK3_AXE, 55, 62);
	DropKind(IK3_CHEERSTICK, 55, 62);
	DropKind(IK3_KNUCKLEHAMMER, 55, 62);
	DropKind(IK3_WAND, 55, 62);
	DropKind(IK3_STAFF, 55, 62);
	DropKind(IK3_HELMET, 55, 62);
	DropKind(IK3_SUIT, 55, 62);
	DropKind(IK3_GAUNTLET, 55, 62);
	DropKind(IK3_BOOTS, 55, 62);
	DropKind(IK3_SHIELD, 55, 62);
	DropKind(IK3_BOW, 55, 62);
	DropKind(IK3_YOYO, 55, 62);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_NUCTUWHEEL, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_NUCTUWHEEL, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSTEW, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	SetCallHelper( 100, MI_NUCTUVEHICLE3, 5, TRUE);
	SetCallHelper( 100, MI_NUCTUVEHICLE2, 5, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_NUCTUVEHICLE3
			recovery 10 50 100 m 
                         
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}

// Zombiger
MI_ZOMBIGER1
{
	Maxitem = 2;
	DropGold(126, 182);
	DropKind(IK3_SWD, 54, 59);
	DropKind(IK3_AXE, 54, 59);
	DropKind(IK3_CHEERSTICK, 54, 59);
	DropKind(IK3_KNUCKLEHAMMER, 54, 59);
	DropKind(IK3_WAND, 54, 59);
	DropKind(IK3_STAFF, 54, 59);
	DropKind(IK3_SUIT, 54, 59);
	DropKind(IK3_GAUNTLET, 54, 59);
	DropKind(IK3_SHIELD, 54, 59);
	DropKind(IK3_BOW, 54, 59);
	DropKind(IK3_YOYO, 54, 59);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_ZOMBYHOE, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_ZOMBIGER3, 1, TRUE);
	SetCallHelper( 100, MI_ZOMBIGER2, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 50 
                        Berserk 20 1.2            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_ZOMBIGER2
{

	Maxitem = 2;
	DropGold(126, 182);
	DropKind(IK3_HELMET, 54, 59);
	DropKind(IK3_GAUNTLET, 54, 59);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 


	DropItem(II_GEN_GEM_GEM_ZOMBYHOE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_ZOMBIGER1, 2, TRUE);
	SetCallHelper( 100, MI_ZOMBIGER3, 1, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			KeepRangeattack 10
			evade 30            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}

MI_ZOMBIGER3
{
	Maxitem = 2;
	DropGold(126, 182);
	DropKind(IK3_SWD, 54, 59);
	DropKind(IK3_AXE, 54, 59);
	DropKind(IK3_CHEERSTICK, 54, 59);
	DropKind(IK3_KNUCKLEHAMMER, 54, 59);
	DropKind(IK3_WAND, 54, 59);
	DropKind(IK3_STAFF, 54, 59);
	DropKind(IK3_HELMET, 54, 59);
	DropKind(IK3_SUIT, 54, 59);
	DropKind(IK3_GAUNTLET, 54, 59);
	DropKind(IK3_BOOTS, 54, 59);
	DropKind(IK3_SHIELD, 54, 59);
	DropKind(IK3_BOW, 54, 59);
	DropKind(IK3_YOYO, 54, 59);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 


	DropItem(II_GEN_GEM_GEM_ZOMBYHOE, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_ZOMBIGER1, 2, TRUE);
	SetCallHelper( 100, MI_ZOMBIGER2, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
                        Rangeattack 6            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_ZOMBIGER4
{
	Maxitem = 5;
	DropGold(313, 454);

	DropItem(II_GEN_JEW_NEC_FPNECKLACE05, 4166000, 0, 1);

	DropKind(IK3_SWD, 56, 63);
	DropKind(IK3_AXE, 56, 63);
	DropKind(IK3_CHEERSTICK, 56, 63);
	DropKind(IK3_KNUCKLEHAMMER, 56, 63);
	DropKind(IK3_WAND, 56, 63);
	DropKind(IK3_STAFF, 56, 63);
	DropKind(IK3_HELMET, 56, 63);
	DropKind(IK3_SUIT, 56, 63);
	DropKind(IK3_GAUNTLET, 56, 63);
	DropKind(IK3_BOOTS, 56, 63);
	DropKind(IK3_SHIELD, 56, 63);
	DropKind(IK3_BOW, 56, 63);
	DropKind(IK3_YOYO, 56, 63);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_ZOMBYHOE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_ZOMBYHOE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL600,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	SetCallHelper( 100, MI_ZOMBIGER3, 5, TRUE);
	SetCallHelper( 100, MI_ZOMBIGER2, 5, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_ZOMBIGER3
			recovery 10 50 100 m         
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}

// Party hunting monsters

MI_FLYBAT1
{
	Maxitem = 4;
	DropGold(45, 66);
	DropKind(IK3_SWD, 19, 23);
	DropKind(IK3_AXE, 19, 23);
	DropKind(IK3_CHEERSTICK, 19, 23);
	DropKind(IK3_KNUCKLEHAMMER, 19, 23);
	DropKind(IK3_WAND, 19, 23);
	DropKind(IK3_STAFF, 19, 23);
	DropKind(IK3_SUIT, 19, 23);
	DropKind(IK3_GAUNTLET, 19, 23);
	DropKind(IK3_SHIELD, 19, 23);
	DropKind(IK3_BOW, 19, 23);
	DropKind(IK3_YOYO, 19, 23);
	
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 
	

	DropItem(II_GEN_GEM_GEM_BATHOOK, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_FLYBAT3, 1, TRUE);
	SetCallHelper( 100, MI_FLYBAT2, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 3
		    }	 
   	}               
}
MI_FLYBAT2
{
	Maxitem = 4;
	DropGold(45, 66);
	DropKind(IK3_HELMET, 19, 23);
	DropKind(IK3_GAUNTLET, 19, 23);
	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 

	DropItem(II_GEN_GEM_GEM_BATHOOK, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_FLYBAT1, 2, TRUE);
	SetCallHelper( 100, MI_FLYBAT3, 1, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 5
		    }	
   	}               
	
}
MI_FLYBAT3
{
	Maxitem = 4;
	DropGold(45, 66);
	DropKind(IK3_SWD, 19, 23);
	DropKind(IK3_AXE, 19, 23);
	DropKind(IK3_CHEERSTICK, 19, 23);
	DropKind(IK3_KNUCKLEHAMMER, 19, 23);
	DropKind(IK3_WAND, 19, 23);
	DropKind(IK3_STAFF, 19, 23);
	DropKind(IK3_HELMET, 19, 23);
	DropKind(IK3_SUIT, 19, 23);
	DropKind(IK3_GAUNTLET, 19, 23);
	DropKind(IK3_BOOTS, 19, 23);
	DropKind(IK3_SHIELD, 19, 23);
	DropKind(IK3_BOW, 19, 23);
	DropKind(IK3_YOYO, 19, 23);	

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1 

	DropItem(II_GEN_GEM_GEM_BATHOOK, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_FLYBAT1, 2, TRUE);
	SetCallHelper( 100, MI_FLYBAT2, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               

}
MI_FLYBAT4
{
	Maxitem = 8;
	DropGold(224, 324);
	DropItem(II_GEN_JEW_NEC_MPNECKLACE03, 4166000, 0, 1);

	DropKind(IK3_SWD, 19, 26);
	DropKind(IK3_AXE, 19, 26);
	DropKind(IK3_CHEERSTICK, 19, 26);
	DropKind(IK3_KNUCKLEHAMMER, 19, 26);
	DropKind(IK3_WAND, 19, 26);
	DropKind(IK3_STAFF, 19, 26);
	DropKind(IK3_HELMET, 19, 26);
	DropKind(IK3_SUIT, 19, 26);
	DropKind(IK3_GAUNTLET, 19, 26);
	DropKind(IK3_BOOTS, 19, 26);
	DropKind(IK3_SHIELD, 19, 26);
	DropKind(IK3_BOW, 19, 26);
	DropKind(IK3_YOYO, 19, 26);
	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_BATHOOK, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_BATHOOK, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	SetCallHelper( 100, MI_FLYBAT3, 5, TRUE);
	SetCallHelper( 100, MI_FLYBAT2, 5, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}


MI_BUCROW1
{
	Maxitem = 4;
	DropGold(54, 78);
	DropKind(IK3_SWD, 31, 35);
	DropKind(IK3_AXE, 31, 35);
	DropKind(IK3_CHEERSTICK, 31, 35);
	DropKind(IK3_KNUCKLEHAMMER, 31, 35);
	DropKind(IK3_WAND, 31, 35);
	DropKind(IK3_STAFF, 31, 35);
	DropKind(IK3_SUIT, 31, 35);
	DropKind(IK3_GAUNTLET, 31, 35);
	DropKind(IK3_SHIELD, 31, 35);
	DropKind(IK3_BOW, 31, 35);
	DropKind(IK3_YOYO, 31, 35);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_BUCORONG, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	
	SetCallHelper( 100, MI_BUCROW2, 2, TRUE);
	SetCallHelper( 100, MI_BUCROW3, 1, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 5
		    }	
   	}               


}
MI_BUCROW2
{
	Maxitem = 4;
	DropGold(54, 78);
	DropKind(IK3_HELMET, 31, 35);
	DropKind(IK3_GAUNTLET, 31, 35);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_BUCORONG, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	
	SetCallHelper( 100, MI_BUCROW1, 2, TRUE);
	SetCallHelper( 100, MI_BUCROW3, 1, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 5
		    }	 
   	}               
}
MI_BUCROW3
{
	Maxitem = 4;
	DropGold(54, 78);
	DropKind(IK3_SWD, 31, 35);
	DropKind(IK3_AXE, 31, 35);
	DropKind(IK3_CHEERSTICK, 31, 35);
	DropKind(IK3_KNUCKLEHAMMER, 31, 35);
	DropKind(IK3_WAND, 31, 35);
	DropKind(IK3_STAFF, 31, 35);
	DropKind(IK3_HELMET, 31, 35);
	DropKind(IK3_SUIT, 31, 35);
	DropKind(IK3_GAUNTLET, 31, 35);
	DropKind(IK3_BOOTS, 31, 35);
	DropKind(IK3_SHIELD, 31, 35);
	DropKind(IK3_BOW, 31, 35);
	DropKind(IK3_YOYO, 31, 35);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_BUCORONG, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_BUCROW2, 2, TRUE);
	SetCallHelper( 100, MI_BUCROW1, 2, TRUE);

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_BUCROW4
{
	Maxitem = 8;
	DropGold(268, 389);

	DropItem(II_GEN_JEW_NEC_FPNECKLACE04, 4166000, 0, 1);

	DropKind(IK3_SWD, 31, 38);
	DropKind(IK3_AXE, 31, 38);
	DropKind(IK3_CHEERSTICK, 31, 38);
	DropKind(IK3_KNUCKLEHAMMER, 31, 38);
	DropKind(IK3_WAND, 31, 38);
	DropKind(IK3_STAFF, 31, 38);
	DropKind(IK3_HELMET, 31, 38);
	DropKind(IK3_SUIT, 31, 38);
	DropKind(IK3_GAUNTLET, 31, 38);
	DropKind(IK3_BOOTS, 31, 38);
	DropKind(IK3_SHIELD, 31, 38);
	DropKind(IK3_BOW, 31, 38);
	DropKind(IK3_YOYO, 31, 38);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_BUCORONG, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_BUCORONG, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_MILK, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);

	SetCallHelper( 100, MI_BUCROW2, 5, TRUE);
	SetCallHelper( 100, MI_BUCROW3, 5, TRUE);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_BUCROW3
			recovery 10 50 100 m
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}


MI_SCOPICON1
{
	Maxitem = 4;
	DropGold(63, 91);
	DropKind(IK3_SWD, 41, 45);
	DropKind(IK3_AXE, 41, 45);
	DropKind(IK3_CHEERSTICK, 41, 45);
	DropKind(IK3_KNUCKLEHAMMER, 41, 45);
	DropKind(IK3_WAND, 41, 45);
	DropKind(IK3_STAFF, 41, 45);
	DropKind(IK3_SUIT, 41, 45);
	DropKind(IK3_GAUNTLET, 41, 45);
	DropKind(IK3_SHIELD, 41, 45);
	DropKind(IK3_BOW, 41, 45);
	DropKind(IK3_YOYO, 41, 45);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_SCOTOOTH, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_SCOPICON2, 2, TRUE);
	SetCallHelper( 100, MI_SCOPICON3, 1, TRUE);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_SCOPICON2
{
	Maxitem = 4;
	DropGold(63, 91);
	DropKind(IK3_HELMET, 41, 45);
	DropKind(IK3_GAUNTLET, 41, 45);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 


	DropItem(II_GEN_GEM_GEM_SCOTOOTH, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	
	SetCallHelper( 100, MI_SCOPICON1, 2, TRUE);
	SetCallHelper( 100, MI_SCOPICON3, 1, TRUE);
	
	m_nAttackFirstRange = 10;
	


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_SCOPICON3
{
	Maxitem = 4;
	DropGold(63, 91);
	DropKind(IK3_SWD, 41, 45);
	DropKind(IK3_AXE, 41, 45);
	DropKind(IK3_CHEERSTICK, 41, 45);
	DropKind(IK3_KNUCKLEHAMMER, 41, 45);
	DropKind(IK3_WAND, 41, 45);
	DropKind(IK3_STAFF, 41, 45);
	DropKind(IK3_HELMET, 41, 45);
	DropKind(IK3_SUIT, 41, 45);
	DropKind(IK3_GAUNTLET, 41, 45);
	DropKind(IK3_BOOTS, 41, 45);
	DropKind(IK3_SHIELD, 41, 45);
	DropKind(IK3_BOW, 41, 45);
	DropKind(IK3_YOYO, 41, 45);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_SCOTOOTH, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_SCOPICON2, 2, TRUE);
	SetCallHelper( 100, MI_SCOPICON1, 2, TRUE);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_SCOPICON4
{
	Maxitem = 8;
	DropGold(313, 454);

	DropItem(II_GEN_JEW_NEC_FPNECKLACE05, 4166000, 0, 1);

	DropKind(IK3_SWD, 41, 48);
	DropKind(IK3_AXE, 41, 48);
	DropKind(IK3_CHEERSTICK, 41, 48);
	DropKind(IK3_KNUCKLEHAMMER, 41, 48);
	DropKind(IK3_WAND, 41, 48);
	DropKind(IK3_STAFF, 41, 48);
	DropKind(IK3_HELMET, 41, 48);
	DropKind(IK3_SUIT, 41, 48);
	DropKind(IK3_GAUNTLET, 41, 48);
	DropKind(IK3_BOOTS, 41, 48);
	DropKind(IK3_SHIELD, 41, 48);
	DropKind(IK3_BOW, 41, 48);
	DropKind(IK3_YOYO, 41, 48);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_SCOTOOTH, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_SCOTOOTH, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_BREAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITJUICE, 600000001, 0, 1);



	SetCallHelper( 100, MI_SCOPICON2, 5, TRUE);
	SetCallHelper( 100, MI_SCOPICON3, 5, TRUE);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_SCOPICON3
			recovery 10 30 100 m
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}


MI_TRANGFOMA1
{
	Maxitem = 4;
	DropGold(70, 102);
	DropKind(IK3_SWD, 49, 53);
	DropKind(IK3_AXE, 49, 53);
	DropKind(IK3_CHEERSTICK, 49, 53);
	DropKind(IK3_KNUCKLEHAMMER, 49, 53);
	DropKind(IK3_WAND, 49, 53);
	DropKind(IK3_STAFF, 49, 53);
	DropKind(IK3_SUIT, 49, 53);
	DropKind(IK3_GAUNTLET, 49, 53);
	DropKind(IK3_SHIELD, 49, 53);
	DropKind(IK3_BOW, 49, 53);
	DropKind(IK3_YOYO, 49, 53);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_RANGLASS, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_TRANGFOMA2, 2, TRUE);
	SetCallHelper( 100, MI_TRANGFOMA3, 1, TRUE);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 5
		    }	
   	}               
}
MI_TRANGFOMA2
{
	Maxitem = 4;
	DropGold(70, 102);
	DropKind(IK3_HELMET, 49, 52);
	DropKind(IK3_GAUNTLET, 49, 52);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_RANGLASS, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	
	SetCallHelper( 100, MI_TRANGFOMA1, 2, TRUE);
	SetCallHelper( 100, MI_TRANGFOMA3, 1, TRUE);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 5
		    }	
   	}               
}
MI_TRANGFOMA3
{
	Maxitem = 4;
	DropGold(70, 102);
	DropKind(IK3_SWD, 49, 53);
	DropKind(IK3_AXE, 49, 53);
	DropKind(IK3_CHEERSTICK, 49, 53);
	DropKind(IK3_KNUCKLEHAMMER, 49, 53);
	DropKind(IK3_WAND, 49, 53);
	DropKind(IK3_STAFF, 49, 53);
	DropKind(IK3_HELMET, 49, 53);
	DropKind(IK3_SUIT, 49, 53);
	DropKind(IK3_GAUNTLET, 49, 53);
	DropKind(IK3_BOOTS, 49, 53);
	DropKind(IK3_SHIELD, 49, 53);
	DropKind(IK3_BOW, 49, 53);
	DropKind(IK3_YOYO, 49, 53);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_RANGLASS, 200000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	

	SetCallHelper( 100, MI_TRANGFOMA2, 2, TRUE);
	SetCallHelper( 100, MI_TRANGFOMA1, 2, TRUE);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			Loot d 5
		    }	
   	}               
}
MI_TRANGFOMA4
{
	Maxitem = 8;
	DropGold(352, 511);

	DropItem(II_GEN_JEW_NEC_HPNECKLACE06, 4166000, 0, 1);

	DropKind(IK3_SWD, 49, 56);
	DropKind(IK3_AXE, 49, 56);
	DropKind(IK3_CHEERSTICK, 49, 56);
	DropKind(IK3_KNUCKLEHAMMER, 49, 56);
	DropKind(IK3_WAND, 49, 56);
	DropKind(IK3_STAFF, 49, 56);
	DropKind(IK3_HELMET, 49, 56);
	DropKind(IK3_SUIT, 49, 56);
	DropKind(IK3_GAUNTLET, 49, 56);
	DropKind(IK3_BOOTS, 49, 56);
	DropKind(IK3_SHIELD, 49, 56);
	DropKind(IK3_BOW, 49, 56);
	DropKind(IK3_YOYO, 49, 56);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_RANGLASS, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_RANGLASS, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL500,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SIXTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_HOTDOG, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITICEWATER, 600000001, 0, 1);

	SetCallHelper( 100, MI_TRANGFOMA2, 5, TRUE);
	SetCallHelper( 100, MI_TRANGFOMA3, 5, TRUE);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_TRANGFOMA3
			recovery 10 30 100 m
                                    
                    }
		#move
		    {
			Loot d 3
		    }	
   	}               
}
MI_CLOCKWORK1
{
	Maxitem = 8;

	DropItem(II_GEN_JEW_EAR_U_EARRING02, 6000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING03, 3000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING04, 15000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING05, 6000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING06, 3000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING07, 15000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING08, 6000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING09, 3000000, 0, 1);

	
	DropItem(II_GEN_JEW_RIN_U_RING02, 6000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING03, 3000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING04, 15000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING05, 6000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING06, 3000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING07, 15000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING08, 6000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING09, 3000000, 0, 1);
	
	
        DropItem(II_ARM_ARM_SHI_RUKENSHIA, 300000000, 0, 1);         
        DropItem(II_ARM_ARM_SHI_TOWRIEN, 300000000, 0, 1);
        DropItem(II_ARM_ARM_SHI_TOEFFIN, 300000000, 0, 1);            
        DropItem(II_ARM_ARM_SHI_CATACOP, 300000000, 0, 1);
        DropItem(II_ARM_ARM_SHI_CATEPO, 300000000, 0, 1); 

	DropItem(II_WEA_SWO_SET01, 300000000, 0, 1);
	DropItem(II_WEA_AXE_SET01, 300000000, 0, 1);
	DropItem(II_WEA_CHE_SET01, 300000000, 0, 1);
	DropItem(II_WEA_WAN_SET01, 300000000, 0, 1);
	DropItem(II_WEA_STA_SET01, 300000000, 0, 1);
	DropItem(II_WEA_KNU_SET01, 300000000, 0, 1);

	DropItem(II_ARM_M_MER_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_M_MER_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_M_MER_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_M_MER_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_M_ASS_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_M_ASS_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_M_ASS_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_M_ASS_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_M_MAG_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_M_MAG_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_M_MAG_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_M_MAG_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_F_MER_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_F_MER_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_F_MER_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_F_MER_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_F_ASS_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_F_ASS_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_F_ASS_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_F_ASS_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_F_MAG_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_F_MAG_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_F_MAG_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_F_MAG_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING01, 3000000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING01, 3000000000, 0, 1);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack
			Berserk 30 2
                        recovery 5 20 100 m            
                    }
		#move
		    {
			
		    }	
   	}               

}


// Darkon section 3 monster item respawns

MI_GRRR1
{
	Maxitem = 2;
	DropGold(54, 78);
	DropKind(IK3_SWD, 53, 67);
	DropKind(IK3_AXE, 53, 67);
	DropKind(IK3_CHEERSTICK, 53, 67);
	DropKind(IK3_KNUCKLEHAMMER, 53, 67);
	DropKind(IK3_WAND, 53, 67);
	DropKind(IK3_STAFF, 53, 67);
	DropKind(IK3_SUIT, 53, 67);
	DropKind(IK3_GAUNTLET, 53, 67);
	DropKind(IK3_SHIELD, 53, 67);
	DropKind(IK3_BOW, 53, 67);
	DropKind(IK3_YOYO, 53, 67);
	DropKind(IK3_THSWD, 53, 67);
	DropKind(IK3_THAXE, 53, 67);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_GRBANDAGE, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	
	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_GRRR2
{
	Maxitem = 2;
	DropGold(55, 80);
	DropKind(IK3_HELMET, 53, 67);
	DropKind(IK3_GAUNTLET, 53, 67);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_GRBANDAGE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_GRRR3
{
	Maxitem = 2;
	DropGold(56, 81);
	DropKind(IK3_SWD, 53, 70);
	DropKind(IK3_AXE, 53, 70);
	DropKind(IK3_CHEERSTICK, 53, 70);
	DropKind(IK3_KNUCKLEHAMMER, 53, 70);
	DropKind(IK3_WAND, 53, 70);
	DropKind(IK3_STAFF, 53, 70);
	DropKind(IK3_HELMET, 53, 70);
	DropKind(IK3_SUIT, 53, 70);
	DropKind(IK3_GAUNTLET, 53, 70);
	DropKind(IK3_BOOTS, 53, 70);
	DropKind(IK3_SHIELD, 53, 70);
	DropKind(IK3_BOW, 53, 70);
	DropKind(IK3_YOYO, 53, 70);
	DropKind(IK3_THSWD, 53, 70);
	DropKind(IK3_THAXE, 53, 70);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_GRBANDAGE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        Rangeattack 6            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_GRRR4
{
	Maxitem = 5;
	DropGold(408, 592);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 60, 73);
	DropKind(IK3_AXE, 60, 73);
	DropKind(IK3_CHEERSTICK, 60, 73);
	DropKind(IK3_KNUCKLEHAMMER, 60, 73);
	DropKind(IK3_WAND, 60, 73);
	DropKind(IK3_STAFF, 60, 73);
	DropKind(IK3_HELMET, 60, 73);
	DropKind(IK3_SUIT, 60, 73);
	DropKind(IK3_GAUNTLET, 60, 73);
	DropKind(IK3_BOOTS, 60, 73);
	DropKind(IK3_SHIELD, 60, 73);
	DropKind(IK3_BOW, 60, 73);
	DropKind(IK3_YOYO, 60, 73);
	DropKind(IK3_THSWD, 60, 73);
	DropKind(IK3_THAXE, 60, 73);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%	


	DropItem(II_GEN_GEM_GEM_GRBANDAGE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_GRBANDAGE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;
	

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_GRRR3
			recovery 10 30 100 m            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}

MI_DUMP1
{
	Maxitem = 2;
	DropGold(57, 83);
	DropKind(IK3_SWD, 55, 65);
	DropKind(IK3_AXE, 55, 65);
	DropKind(IK3_CHEERSTICK, 55, 65);
	DropKind(IK3_KNUCKLEHAMMER, 55, 65);
	DropKind(IK3_WAND, 55, 65);
	DropKind(IK3_STAFF, 55, 65);
	DropKind(IK3_SUIT, 55, 65);
	DropKind(IK3_GAUNTLET, 55, 65);
	DropKind(IK3_SHIELD, 55, 65);
	DropKind(IK3_BOW, 55, 65);
	DropKind(IK3_YOYO, 55, 65);
	DropKind(IK3_THSWD, 55, 65);
	DropKind(IK3_THAXE, 55, 65);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_DUMPTIRE, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60 
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_DUMP2
{
	Maxitem = 2;
	DropGold(58, 84);
	DropKind(IK3_HELMET, 55, 65);
	DropKind(IK3_GAUNTLET, 55, 65);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_DUMPTIRE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        keeprangeattack 5            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_DUMP3
{
	Maxitem = 2;
	DropGold(59, 85);
	DropKind(IK3_SWD, 57, 67);
	DropKind(IK3_AXE, 57, 67);
	DropKind(IK3_CHEERSTICK, 57, 67);
	DropKind(IK3_KNUCKLEHAMMER, 57, 67);
	DropKind(IK3_WAND, 57, 67);
	DropKind(IK3_STAFF, 57, 67);
	DropKind(IK3_HELMET, 57, 67);
	DropKind(IK3_SUIT, 57, 67);
	DropKind(IK3_GAUNTLET, 57, 67);
	DropKind(IK3_BOOTS, 57, 67);
	DropKind(IK3_SHIELD, 57, 67);
	DropKind(IK3_BOW, 57, 67);
	DropKind(IK3_YOYO, 57, 67);
	DropKind(IK3_THSWD, 57, 67);
	DropKind(IK3_THAXE, 57, 67);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_DUMPTIRE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        Rangeattack 6            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_DUMP4
{
	Maxitem = 5;
	DropGold(436, 633);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 62, 73);
	DropKind(IK3_AXE, 62, 73);
	DropKind(IK3_CHEERSTICK, 62, 73);
	DropKind(IK3_KNUCKLEHAMMER, 62, 73);
	DropKind(IK3_WAND, 62, 73);
	DropKind(IK3_STAFF, 62, 73);
	DropKind(IK3_HELMET, 62, 73);
	DropKind(IK3_SUIT, 62, 73);
	DropKind(IK3_GAUNTLET, 62, 73);
	DropKind(IK3_BOOTS, 62, 73);
	DropKind(IK3_SHIELD, 62, 73);
	DropKind(IK3_BOW, 62, 73);
	DropKind(IK3_YOYO, 62, 73);
	DropKind(IK3_THSWD, 62, 73);
	DropKind(IK3_THAXE, 62, 73);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_THUNDER, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SPARK, 15000000, 0, 1); // Element card1 0.5%


	DropItem(II_GEN_GEM_GEM_DUMPTIRE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_DUMPTIRE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        recovery 20 30 100 a
			Berserk 30 1.8
			summon 10 1 MI_DUMP3            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_NAUTREPY1
{
	Maxitem = 2;
	DropGold(61, 89);
	DropKind(IK3_SWD, 60, 70);
	DropKind(IK3_AXE, 60, 70);
	DropKind(IK3_CHEERSTICK, 60, 70);
	DropKind(IK3_KNUCKLEHAMMER, 60, 70);
	DropKind(IK3_WAND, 60, 70);
	DropKind(IK3_STAFF, 60, 70);
	DropKind(IK3_SUIT, 60, 70);
	DropKind(IK3_GAUNTLET, 60, 70);
	DropKind(IK3_SHIELD, 60, 70);
	DropKind(IK3_BOW, 60, 70);
	DropKind(IK3_YOYO, 60, 70);
	DropKind(IK3_THSWD, 60, 70);
	DropKind(IK3_THAXE, 60, 70);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1


	DropItem(II_GEN_GEM_GEM_REPYGLE, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_NAUTREPY2
{
	Maxitem = 2;
	DropGold(62, 90);
	DropKind(IK3_HELMET, 60, 70);
	DropKind(IK3_GAUNTLET, 60, 70);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1
	
	DropItem(II_GEN_GEM_GEM_REPYGLE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_NAUTREPY3
{
	Maxitem = 2;
	DropGold(63, 91);
	DropKind(IK3_SWD, 60, 70);
	DropKind(IK3_AXE, 60, 70);
	DropKind(IK3_CHEERSTICK, 60, 70);
	DropKind(IK3_KNUCKLEHAMMER, 60, 70);
	DropKind(IK3_WAND, 60, 70);
	DropKind(IK3_STAFF, 60, 70);
	DropKind(IK3_HELMET, 60, 70);
	DropKind(IK3_SUIT, 60, 70);
	DropKind(IK3_GAUNTLET, 60, 70);
	DropKind(IK3_BOOTS, 60, 70);
	DropKind(IK3_SHIELD, 60, 70);
	DropKind(IK3_BOW, 60, 70);
	DropKind(IK3_YOYO, 60, 70);
	DropKind(IK3_THSWD, 60, 70);
	DropKind(IK3_THAXE, 60, 70);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_REPYGLE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_NAUTREPY4
{
	Maxitem = 5;
	DropGold(464, 673);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 70, 76);
	DropKind(IK3_AXE, 70, 76);
	DropKind(IK3_CHEERSTICK, 70, 76);
	DropKind(IK3_KNUCKLEHAMMER, 70, 76);
	DropKind(IK3_WAND, 70, 76);
	DropKind(IK3_STAFF, 70, 76);
	DropKind(IK3_HELMET, 70, 76);
	DropKind(IK3_SUIT, 70, 76);
	DropKind(IK3_GAUNTLET, 70, 76);
	DropKind(IK3_BOOTS, 70, 76);
	DropKind(IK3_SHIELD, 70, 76);
	DropKind(IK3_BOW, 70, 76);
	DropKind(IK3_YOYO, 70, 76);
	DropKind(IK3_THSWD, 70, 76);
	DropKind(IK3_THAXE, 70, 76);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_REPYGLE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_REPYGLE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;
	
	
	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        recovery 10 20 100 a
			Berserk 30 1.5
			summon 10 1 MI_NAUTREPY3            
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}

MI_BOO1
{
	Maxitem = 2;
	DropGold(64, 93);
	DropKind(IK3_SWD, 65, 76);
	DropKind(IK3_AXE, 65, 76);
	DropKind(IK3_CHEERSTICK, 65, 76);
	DropKind(IK3_KNUCKLEHAMMER, 65, 76);
	DropKind(IK3_WAND, 65, 76);
	DropKind(IK3_STAFF, 65, 76);
	DropKind(IK3_SUIT, 65, 76);
	DropKind(IK3_GAUNTLET, 65, 76);
	DropKind(IK3_SHIELD, 65, 76);
	DropKind(IK3_BOW, 65, 76);
	DropKind(IK3_YOYO, 65, 76);
	DropKind(IK3_THSWD, 65, 76);
	DropKind(IK3_THAXE, 65, 76);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1	

	DropItem(II_GEN_GEM_GEM_BOOPOSN, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			 
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_BOO2
{
	Maxitem = 2;
	DropGold(66, 96);
	DropKind(IK3_HELMET, 65, 76);
	DropKind(IK3_GAUNTLET, 65, 76);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1	
	
	DropItem(II_GEN_GEM_GEM_BOOPOSN, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_BOO3
{
	Maxitem = 2;
	DropGold(67, 97);
	DropKind(IK3_SWD, 65, 76);
	DropKind(IK3_AXE, 65, 76);
	DropKind(IK3_CHEERSTICK, 65, 76);
	DropKind(IK3_KNUCKLEHAMMER, 65, 76);
	DropKind(IK3_WAND, 65, 76);
	DropKind(IK3_STAFF, 65, 76);
	DropKind(IK3_HELMET, 65, 76);
	DropKind(IK3_SUIT, 65, 76);
	DropKind(IK3_GAUNTLET, 65, 76);
	DropKind(IK3_BOOTS, 65, 76);
	DropKind(IK3_SHIELD, 65, 76);
	DropKind(IK3_BOW, 65, 76);
	DropKind(IK3_YOYO, 65, 76);
	DropKind(IK3_THSWD, 65, 76);
	DropKind(IK3_THAXE, 65, 76);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_BOOPOSN, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_BOO4
{
	Maxitem = 5;
	DropGold(492, 714);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 70, 81);
	DropKind(IK3_AXE, 70, 81);
	DropKind(IK3_CHEERSTICK, 70, 81);
	DropKind(IK3_KNUCKLEHAMMER, 70, 81);
	DropKind(IK3_WAND, 70, 81);
	DropKind(IK3_STAFF, 70, 81);
	DropKind(IK3_HELMET, 70, 81);
	DropKind(IK3_SUIT, 70, 81);
	DropKind(IK3_GAUNTLET, 70, 81);
	DropKind(IK3_BOOTS, 70, 81);
	DropKind(IK3_SHIELD, 70, 81);
	DropKind(IK3_BOW, 70, 81);
	DropKind(IK3_YOYO, 70, 81);
	DropKind(IK3_THSWD, 70, 81);
	DropKind(IK3_THAXE, 70, 81);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_BOOPOSN, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_BOOPOSN, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        recovery 10 30 100 a
			Berserk 30 1.5
			summon 10 1 MI_BOO3            
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}

MI_HOPPRE1
{
	Maxitem = 2;
	DropGold(68, 98);
	DropKind(IK3_SWD, 65, 78);
	DropKind(IK3_AXE, 65, 78);
	DropKind(IK3_CHEERSTICK, 65, 78);
	DropKind(IK3_KNUCKLEHAMMER, 65, 78);
	DropKind(IK3_WAND, 65, 78);
	DropKind(IK3_STAFF, 65, 78);
	DropKind(IK3_SUIT, 65, 78);
	DropKind(IK3_GAUNTLET, 65, 78);
	DropKind(IK3_SHIELD, 65, 78);
	DropKind(IK3_BOW, 65, 78);
	DropKind(IK3_YOYO, 65, 78);
	DropKind(IK3_THSWD, 65, 78);
	DropKind(IK3_THAXE, 65, 78);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 


	DropItem(II_GEN_GEM_GEM_PREWING, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;
	


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_HOPPRE2
{
	Maxitem = 2;
	DropGold(68, 99);
	DropKind(IK3_HELMET, 65, 78);
	DropKind(IK3_GAUNTLET, 65, 78);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_PREWING, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        keeprangeattack 8            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_HOPPRE3
{
	Maxitem = 2;
	DropGold(70, 102);
	DropKind(IK3_SWD, 65, 78);
	DropKind(IK3_AXE, 65, 78);
	DropKind(IK3_CHEERSTICK, 65, 78);
	DropKind(IK3_KNUCKLEHAMMER, 65, 78);
	DropKind(IK3_WAND, 65, 78);
	DropKind(IK3_STAFF, 65, 78);
	DropKind(IK3_HELMET, 65, 78);
	DropKind(IK3_SUIT, 65, 78);
	DropKind(IK3_GAUNTLET, 65, 78);
	DropKind(IK3_BOOTS, 65, 78);
	DropKind(IK3_SHIELD, 65, 78);
	DropKind(IK3_BOW, 65, 78);
	DropKind(IK3_YOYO, 65, 78);
	DropKind(IK3_THSWD, 65, 78);
	DropKind(IK3_THAXE, 65, 78);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1 

	DropItem(II_GEN_GEM_GEM_PREWING, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);


	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_HOPPRE4
{
	Maxitem = 5;
	DropGold(515, 747);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 71, 81);
	DropKind(IK3_AXE, 71, 81);
	DropKind(IK3_CHEERSTICK, 71, 81);
	DropKind(IK3_KNUCKLEHAMMER, 71, 81);
	DropKind(IK3_WAND, 71, 81);
	DropKind(IK3_STAFF, 71, 81);
	DropKind(IK3_HELMET, 71, 81);
	DropKind(IK3_SUIT, 71, 81);
	DropKind(IK3_GAUNTLET, 71, 81);
	DropKind(IK3_BOOTS, 71, 81);
	DropKind(IK3_SHIELD, 71, 81);
	DropKind(IK3_BOW, 71, 81);
	DropKind(IK3_YOYO, 71, 81);
	DropKind(IK3_THSWD, 71, 81);
	DropKind(IK3_THAXE, 71, 81);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_PREWING, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_PREWING, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_HOPPRE3
			recovery 10 20 100 m            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_MUSHPOIE1
{
	Maxitem = 2;
	DropGold(71, 103);
	DropKind(IK3_SWD, 70, 81);
	DropKind(IK3_AXE, 70, 81);
	DropKind(IK3_CHEERSTICK, 70, 81);
	DropKind(IK3_KNUCKLEHAMMER, 70, 81);
	DropKind(IK3_WAND, 70, 81);
	DropKind(IK3_STAFF, 70, 81);
	DropKind(IK3_SUIT, 70, 81);
	DropKind(IK3_GAUNTLET, 70, 81);
	DropKind(IK3_SHIELD, 70, 81);
	DropKind(IK3_BOW, 70, 81);
	DropKind(IK3_YOYO, 70, 81);
	DropKind(IK3_THSWD, 70, 81);
	DropKind(IK3_THAXE, 70, 81);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_POIESPORE, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_MUSHPOIE2
{
	Maxitem = 2;
	DropGold(72, 104);
	DropKind(IK3_HELMET, 71, 81);
	DropKind(IK3_GAUNTLET, 71, 81);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_POIESPORE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_MUSHPOIE3
{
	Maxitem = 2;
	DropGold(73, 106);
	DropKind(IK3_SWD, 71, 81);
	DropKind(IK3_AXE, 71, 81);
	DropKind(IK3_CHEERSTICK, 71, 81);
	DropKind(IK3_KNUCKLEHAMMER, 71, 81);
	DropKind(IK3_WAND, 71, 81);
	DropKind(IK3_STAFF, 71, 81);
	DropKind(IK3_HELMET, 71, 81);
	DropKind(IK3_SUIT, 71, 81);
	DropKind(IK3_GAUNTLET, 71, 81);
	DropKind(IK3_BOOTS, 71, 81);
	DropKind(IK3_SHIELD, 71, 81);
	DropKind(IK3_BOW, 71, 81);
	DropKind(IK3_YOYO, 71, 81);
	DropKind(IK3_THSWD, 71, 81);
	DropKind(IK3_THAXE, 71, 81);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_POIESPORE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_MUSHPOIE4
{
	Maxitem = 5;
	DropGold(537, 779);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 83);
	DropKind(IK3_AXE, 73, 83);
	DropKind(IK3_CHEERSTICK, 73, 83);
	DropKind(IK3_KNUCKLEHAMMER, 73, 83);
	DropKind(IK3_WAND, 73, 83);
	DropKind(IK3_STAFF, 73, 83);
	DropKind(IK3_HELMET, 73, 83);
	DropKind(IK3_SUIT, 73, 83);
	DropKind(IK3_GAUNTLET, 73, 83);
	DropKind(IK3_BOOTS, 73, 83);
	DropKind(IK3_SHIELD, 73, 83);
	DropKind(IK3_BOW, 73, 83);
	DropKind(IK3_YOYO, 73, 83);
	DropKind(IK3_THSWD, 73, 83);
	DropKind(IK3_THAXE, 73, 83);

	DropItem(II_GEN_GEM_GEM_POIESPORE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_POIESPORE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        recovery 10 30 100 a
			Berserk 30 1.8
			summon 10 1 MI_MUSHPOIE3            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}

MI_IREN1
{
	Maxitem = 2;
	DropGold(74, 107);
	DropKind(IK3_SWD, 71, 81);
	DropKind(IK3_AXE, 71, 81);
	DropKind(IK3_CHEERSTICK, 71, 81);
	DropKind(IK3_KNUCKLEHAMMER, 71, 81);
	DropKind(IK3_WAND, 71, 81);
	DropKind(IK3_STAFF, 71, 81);
	DropKind(IK3_SUIT, 71, 81);
	DropKind(IK3_GAUNTLET, 71, 81);
	DropKind(IK3_SHIELD, 71, 81);
	DropKind(IK3_BOW, 71, 81);
	DropKind(IK3_YOYO, 71, 81);
	DropKind(IK3_THSWD, 71, 81);
	DropKind(IK3_THAXE, 71, 81);

	

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_RENYKEN, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60 
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_IREN2
{
	Maxitem = 2;
	DropGold(75, 109);
	DropKind(IK3_HELMET, 71, 81);
	DropKind(IK3_GAUNTLET, 71, 81);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_RENYKEN, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_IREN3
{
	Maxitem = 2;
	DropGold(76, 111);
	DropKind(IK3_SWD, 71, 81);
	DropKind(IK3_AXE, 71, 81);
	DropKind(IK3_CHEERSTICK, 71, 81);
	DropKind(IK3_KNUCKLEHAMMER, 71, 81);
	DropKind(IK3_WAND, 71, 81);
	DropKind(IK3_STAFF, 71, 81);
	DropKind(IK3_HELMET, 71, 81);
	DropKind(IK3_SUIT, 71, 81);
	DropKind(IK3_GAUNTLET, 71, 81);
	DropKind(IK3_BOOTS, 71, 81);
	DropKind(IK3_SHIELD, 71, 81);
	DropKind(IK3_BOW, 71, 81);
	DropKind(IK3_YOYO, 71, 81);
	DropKind(IK3_THSWD, 71, 81);
	DropKind(IK3_THAXE, 71, 81);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_RENYKEN, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_IREN4
{
	Maxitem = 5;
	DropGold(560, 812);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 89);
	DropKind(IK3_AXE, 73, 89);
	DropKind(IK3_CHEERSTICK, 73, 89);
	DropKind(IK3_KNUCKLEHAMMER, 73, 89);
	DropKind(IK3_WAND, 73, 89);
	DropKind(IK3_STAFF, 73, 89);
	DropKind(IK3_HELMET, 73, 89);
	DropKind(IK3_SUIT, 73, 89);
	DropKind(IK3_GAUNTLET, 73, 89);
	DropKind(IK3_BOOTS, 73, 89);
	DropKind(IK3_SHIELD, 73, 89);
	DropKind(IK3_BOW, 73, 89);
	DropKind(IK3_YOYO, 73, 89);
	DropKind(IK3_THSWD, 73, 89);
	DropKind(IK3_THAXE, 73, 89);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_RENYKEN, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_RENYKEN, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

		
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			summon 10 1 MI_IREN3
			recovery 10 30 100 a            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}

MI_WATANGKA1
{
	Maxitem = 2;
	DropGold(77, 112);
	DropKind(IK3_SWD, 71, 83);
	DropKind(IK3_AXE, 71, 83);
	DropKind(IK3_CHEERSTICK, 71, 83);
	DropKind(IK3_KNUCKLEHAMMER, 71, 83);
	DropKind(IK3_WAND, 71, 83);
	DropKind(IK3_STAFF, 71, 83);
	DropKind(IK3_SUIT, 71, 83);
	DropKind(IK3_GAUNTLET, 71, 83);
	DropKind(IK3_SHIELD, 71, 83);
	DropKind(IK3_BOW, 71, 83);
	DropKind(IK3_YOYO, 71, 83);
	DropKind(IK3_THSWD, 71, 83);
	DropKind(IK3_THAXE, 71, 83);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1
	
	DropItem(II_GEN_GEM_GEM_TANGKASK, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_WATANGKA2
{
	Maxitem = 2;
	DropGold(79, 114);
	DropKind(IK3_HELMET, 71, 83);
	DropKind(IK3_GAUNTLET, 71, 83);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_TANGKASK, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        keeprangeattack 5            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_WATANGKA3
{
	Maxitem = 2;
	DropGold(80, 116);
	DropKind(IK3_SWD, 79, 89);
	DropKind(IK3_AXE, 79, 89);
	DropKind(IK3_CHEERSTICK, 79, 89);
	DropKind(IK3_KNUCKLEHAMMER, 79, 89);
	DropKind(IK3_WAND, 79, 89);
	DropKind(IK3_STAFF, 79, 89);
	DropKind(IK3_HELMET, 79, 89);
	DropKind(IK3_SUIT, 79, 89);
	DropKind(IK3_GAUNTLET, 79, 89);
	DropKind(IK3_BOOTS, 79, 89);
	DropKind(IK3_SHIELD, 79, 89);
	DropKind(IK3_BOW, 79, 89);
	DropKind(IK3_YOYO, 79, 89);
	DropKind(IK3_THSWD, 79, 89);
	DropKind(IK3_THAXE, 79, 89);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_FLOOD , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_RAIN, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_TANGKASK, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        recovery 10 10 100 a            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_WATANGKA4
{
	Maxitem = 5;
	DropGold(588, 852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 92);
	DropKind(IK3_AXE, 73, 92);
	DropKind(IK3_CHEERSTICK, 73, 92);
	DropKind(IK3_KNUCKLEHAMMER, 73, 92);
	DropKind(IK3_WAND, 73, 92);
	DropKind(IK3_STAFF, 73, 92);
	DropKind(IK3_HELMET, 73, 92);
	DropKind(IK3_SUIT, 73, 92);
	DropKind(IK3_GAUNTLET, 73, 92);
	DropKind(IK3_BOOTS, 73, 92);
	DropKind(IK3_SHIELD, 73, 92);
	DropKind(IK3_BOW, 73, 92);
	DropKind(IK3_YOYO, 73, 92);
	DropKind(IK3_THSWD, 73, 92);
	DropKind(IK3_THAXE, 73, 92);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_TANGKASK, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_TANGKASK, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                       	Berserk 30 1.5
			summon 10 1 MI_WATANGKA3            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_ANTIQUERY1
{
	Maxitem = 2;
	DropGold(81, 118);
	DropKind(IK3_SWD, 79, 89);
	DropKind(IK3_AXE, 79, 89);
	DropKind(IK3_CHEERSTICK, 79, 89);
	DropKind(IK3_KNUCKLEHAMMER, 79, 89);
	DropKind(IK3_WAND, 79, 89);
	DropKind(IK3_STAFF, 79, 89);
	DropKind(IK3_SUIT, 79, 89);
	DropKind(IK3_GAUNTLET, 79, 89);
	DropKind(IK3_SHIELD, 79, 89);
	DropKind(IK3_BOW, 79, 89);
	DropKind(IK3_YOYO, 79, 89);
	DropKind(IK3_THSWD, 79, 89);
	DropKind(IK3_THAXE, 79, 89);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_ROOTIOE, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			 
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_ANTIQUERY2
{
	Maxitem = 2;
	DropGold(82, 119);
	DropKind(IK3_HELMET, 71, 89);
	DropKind(IK3_GAUNTLET, 71, 89);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_ROOTIOE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	
	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_ANTIQUERY3
{
	Maxitem = 2;
	DropGold(84, 121);
	DropKind(IK3_SWD, 79, 89);
	DropKind(IK3_AXE, 79, 89);
	DropKind(IK3_CHEERSTICK, 79, 89);
	DropKind(IK3_KNUCKLEHAMMER, 79, 89);
	DropKind(IK3_WAND, 79, 89);
	DropKind(IK3_STAFF, 79, 89);
	DropKind(IK3_HELMET, 79, 89);
	DropKind(IK3_SUIT, 79, 89);
	DropKind(IK3_GAUNTLET, 79, 89);
	DropKind(IK3_BOOTS, 79, 89);
	DropKind(IK3_SHIELD, 79, 89);
	DropKind(IK3_BOW, 79, 89);
	DropKind(IK3_YOYO, 79, 89);
	DropKind(IK3_THSWD, 79, 89);
	DropKind(IK3_THAXE, 79, 89);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_SAND, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_ROOTIOE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        
			            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_ANTIQUERY4
{
	Maxitem = 5;
	DropGold(616, 893);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 80, 95);
	DropKind(IK3_AXE, 80, 95);
	DropKind(IK3_CHEERSTICK, 80, 95);
	DropKind(IK3_KNUCKLEHAMMER, 80, 95);
	DropKind(IK3_WAND, 80, 95);
	DropKind(IK3_STAFF, 80, 95);
	DropKind(IK3_HELMET, 80, 95);
	DropKind(IK3_SUIT, 80, 95);
	DropKind(IK3_GAUNTLET, 80, 95);
	DropKind(IK3_BOOTS, 80, 95);
	DropKind(IK3_SHIELD, 80, 95);
	DropKind(IK3_BOW, 80, 95);
	DropKind(IK3_YOYO, 80, 95);
	DropKind(IK3_THSWD, 80, 95);
	DropKind(IK3_THAXE, 80, 95);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_OCEAN, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_FLOOD, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_RIVER, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_LAKE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_RAIN, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_ROOTIOE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_ROOTIOE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        recovery 10 50 100 a 
			Berserk 30 1.5
			summon 10 1 MI_ANTIQUERY3            
                    }
		#move
		    {
			loot d 4 
		    }	
   	}               

}

MI_LUIA1
{
	Maxitem = 2;
	DropGold(84, 122);
	DropKind(IK3_SWD, 80, 92);
	DropKind(IK3_AXE, 80, 92);
	DropKind(IK3_CHEERSTICK, 80, 92);
	DropKind(IK3_KNUCKLEHAMMER, 80, 92);
	DropKind(IK3_WAND, 80, 92);
	DropKind(IK3_STAFF, 80, 92);
	DropKind(IK3_SUIT, 71, 85);
	DropKind(IK3_GAUNTLET, 80, 92);
	DropKind(IK3_SHIELD, 80, 92);
	DropKind(IK3_BOW, 80, 92);
	DropKind(IK3_YOYO, 80, 92);
	DropKind(IK3_THSWD, 80, 92);
	DropKind(IK3_THAXE, 80, 92);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_LUCHEST, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60 
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_LUIA2
{
	Maxitem = 2;
	DropGold(86, 125);
	DropKind(IK3_HELMET, 80, 92);
	DropKind(IK3_GAUNTLET, 80, 92);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_LUCHEST, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_LUIA3
{
	Maxitem = 2;
	DropGold(88, 127);
	DropKind(IK3_SWD, 80, 92);
	DropKind(IK3_AXE, 80, 92);
	DropKind(IK3_CHEERSTICK, 80, 92);
	DropKind(IK3_KNUCKLEHAMMER, 80, 92);
	DropKind(IK3_WAND, 80, 92);
	DropKind(IK3_STAFF, 80, 92);
	DropKind(IK3_HELMET, 80, 92);
	DropKind(IK3_SUIT, 80, 92);
	DropKind(IK3_GAUNTLET, 80, 92);
	DropKind(IK3_BOOTS, 80, 92);
	DropKind(IK3_SHIELD, 80, 92);
	DropKind(IK3_BOW, 80, 92);
	DropKind(IK3_YOYO, 80, 92);
	DropKind(IK3_THSWD, 80, 92);
	DropKind(IK3_THAXE, 80, 92);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_LUCHEST, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;
	

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_LUIA4
{
	Maxitem = 5;
	DropGold(644, 933);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 80, 95);
	DropKind(IK3_AXE, 80, 95);
	DropKind(IK3_CHEERSTICK, 80, 95);
	DropKind(IK3_KNUCKLEHAMMER, 80, 95);
	DropKind(IK3_WAND, 80, 95);
	DropKind(IK3_STAFF, 80, 95);
	DropKind(IK3_HELMET, 80, 95);
	DropKind(IK3_SUIT, 80, 95);
	DropKind(IK3_GAUNTLET, 80, 95);
	DropKind(IK3_BOOTS, 80, 95);
	DropKind(IK3_SHIELD, 80, 95);
	DropKind(IK3_BOW, 80, 95);
	DropKind(IK3_YOYO, 80, 95);
	DropKind(IK3_THSWD, 80, 95);
	DropKind(IK3_THAXE, 80, 95);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%	


	DropItem(II_GEN_GEM_GEM_LUCHEST, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_LUCHEST, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.5
			recovery 10 50 100 m
			summon 10 1 MI_LUIA3            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_GONGURY1
{
	Maxitem = 2;
	DropGold(88, 128);
	DropKind(IK3_SWD, 80, 98);
	DropKind(IK3_AXE, 80, 98);
	DropKind(IK3_CHEERSTICK, 80, 98);
	DropKind(IK3_KNUCKLEHAMMER, 80, 98);
	DropKind(IK3_WAND, 80, 98);
	DropKind(IK3_STAFF, 80, 98);
	DropKind(IK3_SUIT, 80, 98);
	DropKind(IK3_GAUNTLET, 80, 98);
	DropKind(IK3_SHIELD, 80, 98);
	DropKind(IK3_BOW, 80, 98);
	DropKind(IK3_YOYO, 80, 98);
	DropKind(IK3_THSWD, 80, 98);
	DropKind(IK3_THAXE, 80, 98);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_ERONSIMINT, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_GONGURY2
{
	Maxitem = 2;
	DropGold(90, 131);
	DropKind(IK3_HELMET, 80, 98);
	DropKind(IK3_GAUNTLET, 80, 98);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_ERONSIMINT, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                   
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_GONGURY3
{
	Maxitem = 2;
	DropGold(92, 133);
	DropKind(IK3_SWD, 80, 98);
	DropKind(IK3_AXE, 80, 98);
	DropKind(IK3_CHEERSTICK, 80, 98);
	DropKind(IK3_KNUCKLEHAMMER, 80, 98);
	DropKind(IK3_WAND, 80, 98);
	DropKind(IK3_STAFF, 80, 98);
	DropKind(IK3_HELMET, 80, 98);
	DropKind(IK3_SUIT, 80, 98);
	DropKind(IK3_GAUNTLET, 80, 98);
	DropKind(IK3_BOOTS, 80, 98);
	DropKind(IK3_SHIELD, 80, 98);
	DropKind(IK3_BOW, 80, 98);
	DropKind(IK3_YOYO, 80, 98);
	DropKind(IK3_THSWD, 80, 98);
	DropKind(IK3_THAXE, 80, 98);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1


	DropItem(II_GEN_GEM_GEM_ERONSIMINT, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        recovery 10 20 100 a            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_GONGURY4
{
	Maxitem = 5;
	DropGold(672, 974);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 90, 101);
	DropKind(IK3_AXE, 90, 101);
	DropKind(IK3_CHEERSTICK, 90, 101);
	DropKind(IK3_KNUCKLEHAMMER, 90, 101);
	DropKind(IK3_WAND, 90, 101);
	DropKind(IK3_STAFF, 90, 101);
	DropKind(IK3_HELMET, 90, 101);
	DropKind(IK3_SUIT, 90, 101);
	DropKind(IK3_GAUNTLET, 90, 101);
	DropKind(IK3_BOOTS, 90, 101);
	DropKind(IK3_SHIELD, 90, 101);
	DropKind(IK3_BOW, 90, 101);
	DropKind(IK3_YOYO, 90, 101);
	DropKind(IK3_THSWD, 90, 101);
	DropKind(IK3_THAXE, 90, 101);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_ERONSIMINT, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_ERONSIMINT, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.6
			summon 10 1 MI_GONGURY3
			recovery 20 30 100 a           
                    }
		#move
		    {
			loot d 3
		    }	
   	}               

}

MI_SHUHAMMA1
{
	Maxitem = 2;
	DropGold(92, 134);
	DropKind(IK3_SWD, 81, 98);
	DropKind(IK3_AXE, 81, 98);
	DropKind(IK3_CHEERSTICK, 81, 98);
	DropKind(IK3_KNUCKLEHAMMER, 81, 98);
	DropKind(IK3_WAND, 81, 98);
	DropKind(IK3_STAFF, 81, 98);
	DropKind(IK3_SUIT, 81, 98);
	DropKind(IK3_GAUNTLET, 81, 98);
	DropKind(IK3_SHIELD, 81, 98);
	DropKind(IK3_BOW, 81, 98);
	DropKind(IK3_YOYO, 81, 98);
	DropKind(IK3_THSWD, 81, 98);
	DropKind(IK3_THAXE, 81, 98);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_HAMMAMER, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60 
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_SHUHAMMA2
{
	Maxitem = 2;
	DropGold(94, 136);
	DropKind(IK3_HELMET, 81, 98);
	DropKind(IK3_GAUNTLET, 81, 98);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_HAMMAMER, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        keeprangeattack 5            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_SHUHAMMA3
{
	Maxitem = 2;
	DropGold(96, 139);
	DropKind(IK3_SWD, 81, 98);
	DropKind(IK3_AXE, 81, 98);
	DropKind(IK3_CHEERSTICK, 81, 98);
	DropKind(IK3_KNUCKLEHAMMER, 81, 98);
	DropKind(IK3_WAND, 81, 98);
	DropKind(IK3_STAFF, 81, 98);
	DropKind(IK3_HELMET, 81, 98);
	DropKind(IK3_SUIT, 81, 98);
	DropKind(IK3_GAUNTLET, 81, 98);
	DropKind(IK3_BOOTS, 81, 98);
	DropKind(IK3_SHIELD, 81, 98);
	DropKind(IK3_BOW, 81, 98);
	DropKind(IK3_YOYO, 81, 98);
	DropKind(IK3_THSWD, 81, 98);
	DropKind(IK3_THAXE, 81, 98);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_THUNDER , 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1
	DropItem(II_GEN_MAT_ELE_SPARK, 5000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_HAMMAMER, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        Rangeattack 6            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_SHUHAMMA4
{
	Maxitem = 5;
	DropGold(694, 1006);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 80, 101);
	DropKind(IK3_AXE, 80, 101);
	DropKind(IK3_CHEERSTICK, 80, 101);
	DropKind(IK3_KNUCKLEHAMMER, 80, 101);
	DropKind(IK3_WAND, 80, 101);
	DropKind(IK3_STAFF, 80, 101);
	DropKind(IK3_HELMET, 80, 101);
	DropKind(IK3_SUIT, 80, 101);
	DropKind(IK3_GAUNTLET, 80, 101);
	DropKind(IK3_BOOTS, 80, 101);
	DropKind(IK3_SHIELD, 80, 101);
	DropKind(IK3_BOW, 80, 101);
	DropKind(IK3_YOYO, 80, 101);
	DropKind(IK3_THSWD, 80, 101);
	DropKind(IK3_THAXE, 80, 101);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VACCUM, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_STORM, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_CYCLON, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_GALE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_BREEZE, 15000000, 0, 1); // Element card1 0.5%	


	DropItem(II_GEN_GEM_GEM_HAMMAMER, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_HAMMAMER, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Berserk 30 1.6
			summon 10 1 MI_SHUHAMMA3             
                    }
		#move
		    {
			loot d 4
		    }	
   	}               

}

MI_KERN1
{
	Maxitem = 2;
	DropGold(97, 141);
	DropKind(IK3_SWD, 80, 101);
	DropKind(IK3_AXE, 80, 101);
	DropKind(IK3_CHEERSTICK, 80, 101);
	DropKind(IK3_KNUCKLEHAMMER, 80, 101);
	DropKind(IK3_WAND, 80, 101);
	DropKind(IK3_STAFF, 80, 101);
	DropKind(IK3_SUIT, 80, 101);
	DropKind(IK3_GAUNTLET, 80, 101);
	DropKind(IK3_SHIELD, 80, 101);
	DropKind(IK3_BOW, 80, 101);
	DropKind(IK3_YOYO, 80, 101);
	DropKind(IK3_THSWD, 80, 101);
	DropKind(IK3_THAXE, 80, 101);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_RNAMOND, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			 
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_KERN2
{
	Maxitem = 2;
	DropGold(99, 143);
	DropKind(IK3_HELMET, 80, 101);
	DropKind(IK3_GAUNTLET, 80, 101);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_RNAMOND, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	
	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_KERN3
{
	Maxitem = 2;
	DropGold(99, 143);
	DropKind(IK3_SWD, 80, 101);
	DropKind(IK3_AXE, 80, 101);
	DropKind(IK3_CHEERSTICK, 80, 101);
	DropKind(IK3_KNUCKLEHAMMER, 80, 101);
	DropKind(IK3_WAND, 80, 101);
	DropKind(IK3_STAFF, 80, 101);
	DropKind(IK3_HELMET, 80, 101);
	DropKind(IK3_SUIT, 80, 101);
	DropKind(IK3_GAUNTLET, 80, 101);
	DropKind(IK3_BOOTS, 80, 101);
	DropKind(IK3_SHIELD, 80, 101);
	DropKind(IK3_BOW, 80, 101);
	DropKind(IK3_YOYO, 80, 101);
	DropKind(IK3_THSWD, 80, 101);
	DropKind(IK3_THAXE, 80, 101);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_MAGMA, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1

	DropItem(II_GEN_GEM_GEM_RNAMOND, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        recovery 20 10 100 a            
                    }
		#move
		    {
			loot d 9
		    }	
   	}               
}

MI_KERN4
{
	Maxitem = 5;
	DropGold(694, 1006);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 90, 104);
	DropKind(IK3_AXE, 90, 104);
	DropKind(IK3_CHEERSTICK, 90, 104);
	DropKind(IK3_KNUCKLEHAMMER, 90, 104);
	DropKind(IK3_WAND, 90, 104);
	DropKind(IK3_STAFF, 90, 104);
	DropKind(IK3_HELMET, 90, 104);
	DropKind(IK3_SUIT, 90, 104);
	DropKind(IK3_GAUNTLET, 90, 104);
	DropKind(IK3_BOOTS, 90, 104);
	DropKind(IK3_SHIELD, 90, 104);
	DropKind(IK3_BOW, 90, 104);
	DropKind(IK3_YOYO, 90, 104);
	DropKind(IK3_THSWD, 90, 104);
	DropKind(IK3_THAXE, 90, 104);

	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_DESERT, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_STONE, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_SAND, 15000000, 0, 1); // Element card1 0.5%	


	DropItem(II_GEN_GEM_GEM_RNAMOND, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_RNAMOND, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;

	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Recovery 10 50 100 m
			Berserk 30 1.5
			summon 10 1 MI_KERN3            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}

MI_GLAPHAN1
{
	Maxitem = 2;
	DropGold(99, 142);
	DropKind(IK3_SWD, 90, 104);
	DropKind(IK3_AXE, 90, 104);
	DropKind(IK3_CHEERSTICK, 90, 104);
	DropKind(IK3_KNUCKLEHAMMER, 90, 104);
	DropKind(IK3_WAND, 90, 104);
	DropKind(IK3_STAFF, 90, 104);
	DropKind(IK3_SUIT, 90, 104);
	DropKind(IK3_GAUNTLET, 90, 104);
	DropKind(IK3_SHIELD, 90, 104);
	DropKind(IK3_BOW, 90, 104);
	DropKind(IK3_YOYO, 90, 104);
	DropKind(IK3_THSWD, 90, 104);
	DropKind(IK3_THAXE, 90, 104);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_PHANBUBLE, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60 
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_GLAPHAN2
{
	Maxitem = 2;
	DropGold(99, 143);
	DropKind(IK3_HELMET, 85, 104);
	DropKind(IK3_GAUNTLET, 85, 104);

	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_PHANBUBLE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_GLAPHAN3
{
	Maxitem = 2;
	DropGold(99, 143);
	DropKind(IK3_SWD, 90, 104);
	DropKind(IK3_AXE, 90, 104);
	DropKind(IK3_CHEERSTICK, 90, 104);
	DropKind(IK3_KNUCKLEHAMMER, 90, 104);
	DropKind(IK3_WAND, 90, 104);
	DropKind(IK3_STAFF, 90, 104);
	DropKind(IK3_HELMET, 90, 104);
	DropKind(IK3_SUIT, 90, 104);
	DropKind(IK3_GAUNTLET, 90, 104);
	DropKind(IK3_BOOTS, 90, 104);
	DropKind(IK3_SHIELD, 90, 104);
	DropKind(IK3_BOW, 90, 104);
	DropKind(IK3_YOYO, 90, 104);
	DropKind(IK3_THSWD, 90, 104);
	DropKind(IK3_THAXE, 90, 104);

	
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Piercing dice4
	DropItem(II_GEN_MAT_ELE_STORM, 1875000, 0, 1); // Socket card4
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Piercing dice3 
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 
	DropItem(II_GEN_MAT_ELE_BREEZE, 5000000, 0, 1); // Socket card1

	DropItem(II_GEN_GEM_GEM_PHANBUBLE, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                                    
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_GLAPHAN4
{
	Maxitem = 5;
	DropGold(694, 1006);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 95, 104);
	DropKind(IK3_AXE, 95, 104);
	DropKind(IK3_CHEERSTICK, 95, 104);
	DropKind(IK3_KNUCKLEHAMMER, 95, 104);
	DropKind(IK3_WAND, 95, 104);
	DropKind(IK3_STAFF, 95, 104);
	DropKind(IK3_HELMET, 95, 104);
	DropKind(IK3_SUIT, 95, 104);
	DropKind(IK3_GAUNTLET, 95, 104);
	DropKind(IK3_BOOTS, 95, 104);
	DropKind(IK3_SHIELD, 95, 104);
	DropKind(IK3_BOW, 95, 104);
	DropKind(IK3_YOYO, 95, 104);
	DropKind(IK3_THSWD, 95, 104);
	DropKind(IK3_THAXE, 95, 104);

	
	DropItem(II_GEN_MAT_DIE_TWELVE, 12500, 0, 1); // Power dice5 0.00125%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 75000, 0, 1); // Element card5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 75000, 0, 1); // Power dice4 0.0025%
	DropItem(II_GEN_MAT_ELE_MAGMA, 150000, 0, 1); // Element card4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1875000, 0, 1); // Power dice3 0.0625%
	DropItem(II_GEN_MAT_ELE_FLAME, 3750000, 0, 1); // Element card3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.125%
	DropItem(II_GEN_MAT_ELE_TOUCH, 7500000, 0, 1); // Element card2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.25%
	DropItem(II_GEN_MAT_ELE_CANDLE, 15000000, 0, 1); // Element card1 0.5%

	DropItem(II_GEN_GEM_GEM_PHANBUBLE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_PHANBUBLE, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	

	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        summon 10 1 MI_GLAPHAN3
			Berserk 30 1.8
			recovery 10 40 100 m            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}

MI_MUFFRIN1
{
	Maxitem = 2;
	DropGold(176, 256);
	DropKind(IK3_SWD, 71, 75);
	DropKind(IK3_AXE, 71, 75);
	DropKind(IK3_CHEERSTICK, 71, 75);
	DropKind(IK3_KNUCKLEHAMMER, 71, 75);
	DropKind(IK3_WAND, 71, 75);
	DropKind(IK3_STAFF, 71, 75);
	DropKind(IK3_SUIT, 71, 75);
	DropKind(IK3_GAUNTLET, 71, 75);
	DropKind(IK3_SHIELD, 71, 75);

	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 300000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 60 
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_MUFFRIN2
{
	Maxitem = 2;
	DropGold(176, 256);
	DropKind(IK3_HELMET, 71, 75);
	DropKind(IK3_GAUNTLET, 71, 75);

	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 10;
	


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack  
                        keeprangeattack 5            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_MUFFRIN3
{
	Maxitem = 2;
	DropGold(180, 264);
	DropKind(IK3_SWD, 71, 75);
	DropKind(IK3_AXE, 71, 75);
	DropKind(IK3_CHEERSTICK, 71, 75);
	DropKind(IK3_KNUCKLEHAMMER, 71, 75);
	DropKind(IK3_WAND, 71, 75);
	DropKind(IK3_STAFF, 71, 75);
	DropKind(IK3_HELMET, 71, 75);
	DropKind(IK3_SUIT, 71, 75);
	DropKind(IK3_GAUNTLET, 71, 75);
	DropKind(IK3_BOOTS, 71, 75);
	DropKind(IK3_SHIELD, 71, 75);

	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 10;



	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                        Rangeattack 6            
                    }
		#move
		    {
			
		    }	
   	}               
}

MI_MUFFRIN4
{
	Maxitem = 5;
	DropGold(660, 958);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 79);
	DropKind(IK3_AXE, 73, 79);
	DropKind(IK3_CHEERSTICK, 73, 79);
	DropKind(IK3_KNUCKLEHAMMER, 73, 79);
	DropKind(IK3_WAND, 73, 79);
	DropKind(IK3_STAFF, 73, 79);
	DropKind(IK3_HELMET, 73, 79);
	DropKind(IK3_SUIT, 73, 79);
	DropKind(IK3_GAUNTLET, 73, 79);
	DropKind(IK3_BOOTS, 73, 79);
	DropKind(IK3_SHIELD, 73, 79);

	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_BOMBTIMER, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 10;


	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                        Rangeattack 10
			Berserk 30 1.5            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}



// Dungeon monsters
MI_DUFEFERN1
{
	Maxitem = 2;
	DropGold(30, 44);
	DropKind(IK3_HELMET, 19, 22);
	DropKind(IK3_GAUNTLET, 19, 22);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_RIVER, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_LAKE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_RAIN, 50000000, 0, 1); // Element card1 0.1%
	
	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	DropItem(II_GEN_GEM_GEM_DUTARINROOT, 300000000, 0, 1);
	

	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);
	
	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 20 cunning sam 
                                   
                    }
		#move
		    {
			
		    }	
   	}               

}
MI_DUFEFERN2
{
	Maxitem = 2;
	DropGold(30, 44);
	DropKind(IK3_SWD, 19, 23);
	DropKind(IK3_AXE, 19, 23);
	DropKind(IK3_CHEERSTICK, 19, 23);
	DropKind(IK3_KNUCKLEHAMMER, 19, 23);
	DropKind(IK3_WAND, 19, 23);
	DropKind(IK3_STAFF, 19, 23);
	DropKind(IK3_HELMET, 19, 23);
	DropKind(IK3_SUIT, 19, 23);
	DropKind(IK3_GAUNTLET, 19, 23);
	DropKind(IK3_BOOTS, 19, 23);
	DropKind(IK3_SHIELD, 19, 23);
	DropKind(IK3_BOW, 19, 23);
	DropKind(IK3_YOYO, 19, 23);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_SAND, 50000000, 0, 1); // Element card1 0.1%		

	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);

	DropItem(II_GEN_GEM_GEM_DUTARINROOT, 300000000, 0, 1);
	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam
                        
                        berserk 20 1.25           
                    }
		#move
		    {
			loot d 5
		    }	
   	}               

}
MI_DUFEFERN3
{
	Maxitem = 5;
	DropGold(224, 324);
	DropItem(II_GEN_JEW_NEC_MPNECKLACE03, 4166000, 0, 1);

	DropKind(IK3_SWD, 19, 26);
	DropKind(IK3_AXE, 19, 26);
	DropKind(IK3_CHEERSTICK, 19, 26);
	DropKind(IK3_KNUCKLEHAMMER, 19, 26);
	DropKind(IK3_WAND, 19, 26);
	DropKind(IK3_STAFF, 19, 26);
	DropKind(IK3_HELMET, 19, 26);
	DropKind(IK3_SUIT, 19, 26);
	DropKind(IK3_GAUNTLET, 19, 26);
	DropKind(IK3_BOOTS, 19, 26);
	DropKind(IK3_SHIELD, 19, 26);
	DropKind(IK3_BOW, 19, 26);
	DropKind(IK3_YOYO, 19, 26);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_OCEAN, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_FLOOD, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_RIVER, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_LAKE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_RAIN, 30000000, 0, 1); // Element card1 1%
	
	DropItem(II_GEN_GEM_GEM_DUTARINROOT, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_DUTARINROOT, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL200,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FOUTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);


	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);
	DropItem(II_SYS_SYS_KEY_SILVER, 20000000, 0, 1);

	m_dwAttackMoveDelay = 0;
	m_dwRunawayDelay = 1000;
	SetRunAway( 10, 0, 1 );
	m_nAttackFirstRange = 10;


	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack
                          
                                    
                    }
		#move
		    {
			loot d 5
		    }	
   	}            
}
MI_DUNYANGNYANG1
{
	Maxitem = 2;
	DropGold(31, 45);
	DropKind(IK3_HELMET, 21, 24);
	DropKind(IK3_GAUNTLET, 21, 24);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_SPARK, 50000000, 0, 1); // Element card1 0.1%
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_GEM_GEM_DUSTARSTONE, 300000000, 0, 1);
	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);

	m_nAttackFirstRange = 10;
	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 30 cunning sam
                                    
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_DUNYANGNYANG2
{
	Maxitem = 2;
	DropGold(32, 46);
	DropKind(IK3_SWD, 21, 25);
	DropKind(IK3_AXE, 21, 25);
	DropKind(IK3_CHEERSTICK, 21, 25);
	DropKind(IK3_KNUCKLEHAMMER, 21, 25);
	DropKind(IK3_WAND, 21, 25);
	DropKind(IK3_STAFF, 21, 25);
	DropKind(IK3_HELMET, 21, 25);
	DropKind(IK3_SUIT, 21, 25);
	DropKind(IK3_GAUNTLET, 21, 25);
	DropKind(IK3_BOOTS, 21, 25);
	DropKind(IK3_SHIELD, 21, 25);
	DropKind(IK3_BOW, 21, 25);
	DropKind(IK3_YOYO, 21, 25);
	
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 0.1%
	DropItem(II_GEN_GEM_GEM_DUSTARSTONE, 300000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam
                        
                                    
                    }
		#move
		    {
			
		    }	
   	}              
}
MI_DUNYANGNYANG3
{
	Maxitem = 5;
	DropGold(229, 332);

	DropItem(II_GEN_JEW_NEC_FPNECKLACE03, 4166000, 0, 1);
	
	DropKind(IK3_SWD, 21, 28);
	DropKind(IK3_AXE, 21, 28);
	DropKind(IK3_CHEERSTICK, 21, 28);
	DropKind(IK3_KNUCKLEHAMMER, 21, 28);
	DropKind(IK3_WAND, 21, 28);
	DropKind(IK3_STAFF, 21, 28);
	DropKind(IK3_HELMET, 21, 28);
	DropKind(IK3_SUIT, 21, 28);
	DropKind(IK3_GAUNTLET, 21, 28);
	DropKind(IK3_BOOTS, 21, 28);
	DropKind(IK3_SHIELD, 21, 28);
	DropKind(IK3_BOW, 21, 28);
	DropKind(IK3_YOYO, 21, 28);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_THUNDER, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_SPARK, 30000000, 0, 1); // Element card1 1%
	DropItem(II_GEN_GEM_GEM_DUSTARSTONE, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_DUSTARSTONE, 1000000000, 0, 1);
	DropItem(II_GEN_REF_REF_THIRD, 420000000, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_INS_CHOCOLATE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);
	DropItem(II_SYS_SYS_KEY_SILVER, 20000000, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                        Berserk 20 1.4            
                    }
		#move
		    {
			loot d 3
		    }	
   	}               
}
MI_DUBANG1
{
	Maxitem = 2;
	DropGold(32, 46);
	DropKind(IK3_HELMET, 23, 26);
	DropKind(IK3_GAUNTLET, 23, 26);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_SAND, 50000000, 0, 1); // Element card1 0.1%

	DropItem(II_GEN_GEM_GEM_DUGOLDENWING, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);



	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 10  
                        berserk 20 1.2            
                    }
		#move
		    {
			
		    }	
   	}            

}
MI_DUBANG2
{
	Maxitem = 2;
	DropGold(32, 47);
	DropKind(IK3_SWD, 23, 27);
	DropKind(IK3_AXE, 23, 27);
	DropKind(IK3_CHEERSTICK, 23, 27);
	DropKind(IK3_KNUCKLEHAMMER, 23, 27);
	DropKind(IK3_WAND, 23, 27);
	DropKind(IK3_STAFF, 23, 27);
	DropKind(IK3_HELMET, 23, 27);
	DropKind(IK3_SUIT, 23, 27);
	DropKind(IK3_GAUNTLET, 23, 27);
	DropKind(IK3_BOOTS, 23, 27);
	DropKind(IK3_SHIELD, 23, 27);
	DropKind(IK3_BOW, 23, 27);
	DropKind(IK3_YOYO, 23, 27);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_SPARK, 50000000, 0, 1); // Element card1 0.1%
	
	DropItem(II_GEN_GEM_GEM_DUGOLDENWING, 300000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);



	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning sam
                        
                        Evade 10            
                    }
		#move
		    {
			
		    }	
   	}   
}
MI_DUBANG3
{
	Maxitem = 5;
	DropGold(240, 349);
	DropKind(IK3_SWD, 23, 30);
	DropKind(IK3_AXE, 23, 30);
	DropKind(IK3_CHEERSTICK, 23, 30);
	DropKind(IK3_KNUCKLEHAMMER, 23, 30);
	DropKind(IK3_WAND, 23, 30);
	DropKind(IK3_STAFF, 23, 30);
	DropKind(IK3_HELMET, 23, 30);
	DropKind(IK3_SUIT, 23, 30);
	DropKind(IK3_GAUNTLET, 23, 30);
	DropKind(IK3_BOOTS, 23, 30);
	DropKind(IK3_SHIELD, 23, 30);
	DropKind(IK3_BOW, 23, 30);
	DropKind(IK3_YOYO, 23, 30);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_DESERT, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_STONE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_SAND, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_GEM_GEM_DUGOLDENWING, 1000000000, 0, 1);
	DropItem(II_GEN_GEM_GEM_DUGOLDENWING, 1000000000, 0, 1);

	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);



	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);
	DropItem(II_SYS_SYS_KEY_SILVER, 20000000, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack 
                          
                                    
                    }
		#move
		    {
			loot d 4
		    }	
   	}                            

}
MI_WORMVEDUQUE
{
	Maxitem = 5;
	DropGold(240, 349);
	DropKind(IK3_SWD, 23, 40);
	DropKind(IK3_AXE, 23, 40);
	DropKind(IK3_CHEERSTICK, 23, 40);
	DropKind(IK3_KNUCKLEHAMMER, 23, 40);
	DropKind(IK3_WAND, 23, 40);
	DropKind(IK3_STAFF, 23, 40);
	DropKind(IK3_HELMET, 23, 40);
	DropKind(IK3_SUIT, 23, 40);
	DropKind(IK3_GAUNTLET, 23, 40);
	DropKind(IK3_BOOTS, 23, 40);
	DropKind(IK3_SHIELD, 23, 40);
	DropKind(IK3_BOW, 23, 40);
	DropKind(IK3_YOYO, 23, 40);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_MAGMA, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_FLAME, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_TOUCH, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_CANDLE, 30000000, 0, 1); // Element card1 1%
	
	DropItem(II_GEN_GEM_GEM_WORMVEDUQUEHAIR, 300000000, 0, 1);

	DropItem(II_SYS_SYS_KEY_COPPER, 200000000, 0, 1);
	DropItem(II_SYS_SYS_KEY_SILVER, 200000000, 0, 1);
	DropItem(II_SYS_SYS_KEY_GOLD, 20000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL300,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_SEAFOODPANCAKE, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_PINEAPPLECONE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;
	
	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
			summon 10 2 MI_VICEVEDUQUE
                          
                                    
                    }
		#move
		    {
			loot d 2
		    }	
   	}               

}
MI_SERUSURIEL
{
	Maxitem = 5;
	DropGold(240, 349);
	DropKind(IK3_SWD, 23, 45);
	DropKind(IK3_AXE, 23, 45);
	DropKind(IK3_CHEERSTICK, 23, 45);
	DropKind(IK3_KNUCKLEHAMMER, 23, 45);
	DropKind(IK3_WAND, 23, 45);
	DropKind(IK3_STAFF, 23, 45);
	DropKind(IK3_HELMET, 23, 45);
	DropKind(IK3_SUIT, 23, 45);
	DropKind(IK3_GAUNTLET, 23, 45);
	DropKind(IK3_BOOTS, 23, 45);
	DropKind(IK3_SHIELD, 23, 45);
	DropKind(IK3_BOW, 23, 45);
	DropKind(IK3_YOYO, 23, 45);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_VACCUM, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_STORM, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_CYCLON, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_GALE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_BREEZE, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_POT_DRI_VITAL700,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_SEVENTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_STEAMEDSEAFOOD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_FRUITSHERBET, 600000001, 0, 1);
	
	DropItem(II_GEN_GEM_GEM_SERUSURIELHAIR, 30000000, 0, 1);
	


	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
			summon 30 5 MI_VICEVEDUQUE
			recovery 20 70 100 m
			berserk 10 1.5                
                    }
		#move
		    {
			loot d 2
		    }	
   	}               

}
MI_VICEVEDUQUE
{
	Maxitem = 2;
	DropGold(39, 56);

	DropKind(IK3_SWD, 23, 35);
	DropKind(IK3_AXE, 23, 35);
	DropKind(IK3_CHEERSTICK, 23, 35);
	DropKind(IK3_KNUCKLEHAMMER, 23, 35);
	DropKind(IK3_WAND, 23, 35);
	DropKind(IK3_STAFF, 23, 35);
	DropKind(IK3_HELMET, 23, 35);
	DropKind(IK3_SUIT, 23, 35);
	DropKind(IK3_GAUNTLET, 23, 35);
	DropKind(IK3_BOOTS, 23, 35);
	DropKind(IK3_SHIELD, 23, 35);
	DropKind(IK3_BOW, 23, 35);
	DropKind(IK3_YOYO, 23, 35);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_OCEAN, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_FLOOD, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_RIVER, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_LAKE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_RAIN, 30000000, 0, 1); // Element card1 1%
	

	DropItem(II_GEN_POT_DRI_VITAL400,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_FIFTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_FISHSOUP, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_BANANAJUJUBAR, 600000001, 0, 1);


	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			Attack cunning low
                    }
		#move
		    {
			loot d 2
		    }	
   	}               

}
MI_GUARDMON1
{

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                        
                    }

		#move
		    {
			
		    }	
   	}   
}

MI_SHURAITURE
{

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		         berserk 10 1.5              
                    }

		#move
		    {
			
		    }	
   	}   
}

MI_REN
{

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		         summon 30 1 MI_AIBATT3
			 berserk 10 1.5              
                    }

		#move
		    {
			
		    }	
   	}   
}

MI_SISIF
{

	m_nAttackFirstRange = 10;	

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		         berserk 15 1.5            
                    }

		#move
		    {
			
		    }	
   	}   
}

MI_RUBO
{

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		         summon 30 1 MI_AIBATT3
			 berserk 10 1.5             
                    }

		#move
		    {
			
		    }	
   	}   
}

// PK guard and monster settings
MI_GUARDIAN
{
	
	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan range 10 chao 100
                    }

		#battle
		    {
			attack
			Helper sam 5000 1
			Rangeattack 10              
                    }

		#move
		    {
			
		    }	
   	}   
}
MI_CHAOGUARDIAN
{

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan range 10 chao 101
                    }

		#battle
		    {
		       attack	
		       Helper sam 5000 1 
		       Rangeattack 10                  
                    }

		#move
		    {
			
		    }	
   	}   
}
MI_PK_FEFERN
{
	DropGold(1, 5);


	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_WAGSAAC
{

	DropGold(1, 5);


	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_MRPUMPKIN
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_GIGGLEBOX
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;	
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_HOBO
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_CARDPUPPET
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_BASQUE
{

	DropGold(1, 5);
	
	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_LEYENA
{

	DropGold(1, 5);
	
	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_STEELKNIGHT
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_VOLT
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);	
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_GARBAGEPIDER
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;	
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_GREEMONG
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_HOPPRE
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_IREN
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_WATANGKA
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_LUIA
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_SHUHAMMA
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_PK_GLAPHAN
{

	DropGold(1, 5);

	DropItem(II_SYS_SYS_KEY_PKENTRANCE,  30000000, 0, 1);
	m_nAttackFirstRange = 10;
	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
// Dekanes dungeon monsters
MI_DU_DKKEAKOON1
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 89);
	DropKind(IK3_AXE, 79, 89);
	DropKind(IK3_CHEERSTICK, 79, 89);
	DropKind(IK3_KNUCKLEHAMMER, 79, 89);
	DropKind(IK3_WAND, 79, 89);
	DropKind(IK3_STAFF, 79, 89);
	DropKind(IK3_HELMET, 79, 89);
	DropKind(IK3_SUIT, 79, 89);
	DropKind(IK3_GAUNTLET, 79, 89);
	DropKind(IK3_BOOTS, 79, 89);
	DropKind(IK3_SHIELD, 79, 89);
	DropKind(IK3_BOW, 79, 89);
	DropKind(IK3_YOYO, 79, 89);
	DropKind(IK3_THSWD, 79, 89);
	DropKind(IK3_THAXE, 79, 89);
	
	
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 0.1%

	//DropItem(II_GEN_GEM_GEM_TANGKASK, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);


	m_nAttackFirstRange = 10;

	AI
	{ 
		#Scan
                    {
		
                    }

		#battle
		    {
			evade 5               
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON2
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 89);
	DropKind(IK3_AXE, 79, 89);
	DropKind(IK3_CHEERSTICK, 79, 89);
	DropKind(IK3_KNUCKLEHAMMER, 79, 89);
	DropKind(IK3_WAND, 79, 89);
	DropKind(IK3_STAFF, 79, 89);
	DropKind(IK3_HELMET, 79, 89);
	DropKind(IK3_SUIT, 79, 89);
	DropKind(IK3_GAUNTLET, 79, 89);
	DropKind(IK3_BOOTS, 79, 89);
	DropKind(IK3_SHIELD, 79, 89);
	DropKind(IK3_BOW, 79, 89);
	DropKind(IK3_YOYO, 79, 89);
	DropKind(IK3_THSWD, 79, 89);
	DropKind(IK3_THAXE, 79, 89);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 0.1%

	//DropItem(II_GEN_GEM_GEM_TANGKASK, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);


	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan range 5 quest 68
                    }

		#battle
		    {
			                 
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON3
{
	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 92);
	DropKind(IK3_AXE, 73, 92);
	DropKind(IK3_CHEERSTICK, 73, 92);
	DropKind(IK3_KNUCKLEHAMMER, 73, 92);
	DropKind(IK3_WAND, 73, 92);
	DropKind(IK3_STAFF, 73, 92);
	DropKind(IK3_HELMET, 73, 92);
	DropKind(IK3_SUIT, 73, 92);
	DropKind(IK3_GAUNTLET, 73, 92);
	DropKind(IK3_BOOTS, 73, 92);
	DropKind(IK3_SHIELD, 73, 92);
	DropKind(IK3_BOW, 73, 92);
	DropKind(IK3_YOYO, 73, 92);
	DropKind(IK3_THSWD, 73, 92);
	DropKind(IK3_THAXE, 73, 92);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_MAGMA, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_FLAME, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_TOUCH, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_CANDLE, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);


	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
	
                    }

		#battle
		    {
			evade 1                
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON4
{
	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 92);
	DropKind(IK3_AXE, 73, 92);
	DropKind(IK3_CHEERSTICK, 73, 92);
	DropKind(IK3_KNUCKLEHAMMER, 73, 92);
	DropKind(IK3_WAND, 73, 92);
	DropKind(IK3_STAFF, 73, 92);
	DropKind(IK3_HELMET, 73, 92);
	DropKind(IK3_SUIT, 73, 92);
	DropKind(IK3_GAUNTLET, 73, 92);
	DropKind(IK3_BOOTS, 73, 92);
	DropKind(IK3_SHIELD, 73, 92);
	DropKind(IK3_BOW, 73, 92);
	DropKind(IK3_YOYO, 73, 92);
	DropKind(IK3_THSWD, 73, 92);
	DropKind(IK3_THAXE, 73, 92);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_MAGMA, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_FLAME, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_TOUCH, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_CANDLE, 30000000, 0, 1); // Element card1 1%
	
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan range 5 quest 68
                    }

		#battle
		    {    
			berserk 10 1.5           
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON5
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 89);
	DropKind(IK3_AXE, 79, 89);
	DropKind(IK3_CHEERSTICK, 79, 89);
	DropKind(IK3_KNUCKLEHAMMER, 79, 89);
	DropKind(IK3_WAND, 79, 89);
	DropKind(IK3_STAFF, 79, 89);
	DropKind(IK3_HELMET, 79, 89);
	DropKind(IK3_SUIT, 79, 89);
	DropKind(IK3_GAUNTLET, 79, 89);
	DropKind(IK3_BOOTS, 79, 89);
	DropKind(IK3_SHIELD, 79, 89);
	DropKind(IK3_BOW, 79, 89);
	DropKind(IK3_YOYO, 79, 89);
	DropKind(IK3_THSWD, 79, 89);
	DropKind(IK3_THAXE, 79, 89);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_SAND, 50000000, 0, 1); // Element card1 0.1%


	//DropItem(II_GEN_GEM_GEM_TANGKASK, 200000000, 0, 1);
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);


	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {

                    }

		#battle
		    {
			evade 1                  
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON6
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 89);
	DropKind(IK3_AXE, 79, 89);
	DropKind(IK3_CHEERSTICK, 79, 89);
	DropKind(IK3_KNUCKLEHAMMER, 79, 89);
	DropKind(IK3_WAND, 79, 89);
	DropKind(IK3_STAFF, 79, 89);
	DropKind(IK3_HELMET, 79, 89);
	DropKind(IK3_SUIT, 79, 89);
	DropKind(IK3_GAUNTLET, 79, 89);
	DropKind(IK3_BOOTS, 79, 89);
	DropKind(IK3_SHIELD, 79, 89);
	DropKind(IK3_BOW, 79, 89);
	DropKind(IK3_YOYO, 79, 89);
	DropKind(IK3_THSWD, 79, 89);
	DropKind(IK3_THAXE, 79, 89);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_SAND, 50000000, 0, 1); // Element card1 0.1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);


	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan range 5 quest 70
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON7
{
	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 92);
	DropKind(IK3_AXE, 73, 92);
	DropKind(IK3_CHEERSTICK, 73, 92);
	DropKind(IK3_KNUCKLEHAMMER, 73, 92);
	DropKind(IK3_WAND, 73, 92);
	DropKind(IK3_STAFF, 73, 92);
	DropKind(IK3_HELMET, 73, 92);
	DropKind(IK3_SUIT, 73, 92);
	DropKind(IK3_GAUNTLET, 73, 92);
	DropKind(IK3_BOOTS, 73, 92);
	DropKind(IK3_SHIELD, 73, 92);
	DropKind(IK3_BOW, 73, 92);
	DropKind(IK3_YOYO, 73, 92);
	DropKind(IK3_THSWD, 73, 92);
	DropKind(IK3_THAXE, 73, 92);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_DESERT, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_STONE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_SAND, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan range 5 quest 70
                    }

		#battle
		    {
			evade 1             
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON8
{
	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 92);
	DropKind(IK3_AXE, 73, 92);
	DropKind(IK3_CHEERSTICK, 73, 92);
	DropKind(IK3_KNUCKLEHAMMER, 73, 92);
	DropKind(IK3_WAND, 73, 92);
	DropKind(IK3_STAFF, 73, 92);
	DropKind(IK3_HELMET, 73, 92);
	DropKind(IK3_SUIT, 73, 92);
	DropKind(IK3_GAUNTLET, 73, 92);
	DropKind(IK3_BOOTS, 73, 92);
	DropKind(IK3_SHIELD, 73, 92);
	DropKind(IK3_BOW, 73, 92);
	DropKind(IK3_YOYO, 73, 92);
	DropKind(IK3_THSWD, 73, 92);
	DropKind(IK3_THAXE, 73, 92);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_OCEAN, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_FLOOD, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_RIVER, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_LAKE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_RAIN, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan range 5 quest 70
                    }

		#battle
		    {    
			berserk 10 1.5
			recovery 20 50 100 m               
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON9
{

	Maxitem = 2;
	DropGold(80, 116);
	DropKind(IK3_SWD, 79, 94);
	DropKind(IK3_AXE, 79, 94);
	DropKind(IK3_CHEERSTICK, 79, 94);
	DropKind(IK3_KNUCKLEHAMMER, 79, 94);
	DropKind(IK3_WAND, 79, 94);
	DropKind(IK3_STAFF, 79, 94);
	DropKind(IK3_HELMET, 79, 94);
	DropKind(IK3_SUIT, 79, 94);
	DropKind(IK3_GAUNTLET, 79, 94);
	DropKind(IK3_BOOTS, 79, 94);
	DropKind(IK3_SHIELD, 79, 94);
	DropKind(IK3_BOW, 79, 94);
	DropKind(IK3_YOYO, 79, 94);
	DropKind(IK3_THSWD, 79, 94);
	DropKind(IK3_THAXE, 79, 94);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_SPARK, 50000000, 0, 1); // Element card1 0.1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    { 
			berserk 10 1.5
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON10
{

	Maxitem = 2;
	DropGold(80, 116);
	DropKind(IK3_SWD, 79, 94);
	DropKind(IK3_AXE, 79, 94);
	DropKind(IK3_CHEERSTICK, 79, 94);
	DropKind(IK3_KNUCKLEHAMMER, 79, 94);
	DropKind(IK3_WAND, 79, 94);
	DropKind(IK3_STAFF, 79, 94);
	DropKind(IK3_HELMET, 79, 94);
	DropKind(IK3_SUIT, 79, 94);
	DropKind(IK3_GAUNTLET, 79, 94);
	DropKind(IK3_BOOTS, 79, 94);
	DropKind(IK3_SHIELD, 79, 94);
	DropKind(IK3_BOW, 79, 94);
	DropKind(IK3_YOYO, 79, 94);
	DropKind(IK3_THSWD, 79, 94);
	DropKind(IK3_THAXE, 79, 94);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_BREEZE, 50000000, 0, 1); // Element card1 0.1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
			berserk 10 1.5
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON11
{

	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 96);
	DropKind(IK3_AXE, 73, 96);
	DropKind(IK3_CHEERSTICK, 73, 96);
	DropKind(IK3_KNUCKLEHAMMER, 73, 96);
	DropKind(IK3_WAND, 73, 96);
	DropKind(IK3_STAFF, 73, 96);
	DropKind(IK3_HELMET, 73, 96);
	DropKind(IK3_SUIT, 73, 96);
	DropKind(IK3_GAUNTLET, 73, 96);
	DropKind(IK3_BOOTS, 73, 96);
	DropKind(IK3_SHIELD, 73, 96);
	DropKind(IK3_BOW, 73, 96);
	DropKind(IK3_YOYO, 73, 96);
	DropKind(IK3_THSWD, 73, 96);
	DropKind(IK3_THAXE, 73, 96);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_LIGHTING, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_THUNDER, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_GENERATOR, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_SPARK, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {  
			berserk 10 1.5           
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKKEAKOON12
{

	Maxitem = 7;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 10000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 10000000, 0, 1);

	DropKind(IK3_SWD, 73, 98);
	DropKind(IK3_AXE, 73, 98);
	DropKind(IK3_CHEERSTICK, 73, 98);
	DropKind(IK3_KNUCKLEHAMMER, 73, 98);
	DropKind(IK3_WAND, 73, 98);
	DropKind(IK3_STAFF, 73, 98);
	DropKind(IK3_HELMET, 73, 98);
	DropKind(IK3_SUIT, 73, 98);
	DropKind(IK3_GAUNTLET, 73, 98);
	DropKind(IK3_BOOTS, 73, 98);
	DropKind(IK3_SHIELD, 73, 98);
	DropKind(IK3_BOW, 73, 98);
	DropKind(IK3_YOYO, 73, 98);
	DropKind(IK3_THSWD, 73, 98);
	DropKind(IK3_THAXE, 73, 98);

	DropItem(II_GEN_MAT_DIE_TWELVE, 300000, 0, 1); // Power dice5 0.01%
	DropItem(II_GEN_MAT_DIE_TEN, 600000, 0, 1); // Power dice4 0.02%
	DropItem(II_GEN_MAT_DIE_EIGHT, 15000000, 0, 1); // Power dice3 0.5%
	DropItem(II_GEN_MAT_DIE_SIX, 30000000, 0, 1); // Power dice2 1%
	DropItem(II_GEN_MAT_DIE_FOUR, 60000000, 0, 1); // Power dice1 2%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {  
			 berserk 10 1.8
		         recovery 20 70 100 a             
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKROACHFL1
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 90);
	DropKind(IK3_AXE, 79, 90);
	DropKind(IK3_CHEERSTICK, 79, 90);
	DropKind(IK3_KNUCKLEHAMMER, 79, 90);
	DropKind(IK3_WAND, 79, 90);
	DropKind(IK3_STAFF, 79, 90);
	DropKind(IK3_HELMET, 79, 90);
	DropKind(IK3_SUIT, 79, 90);
	DropKind(IK3_GAUNTLET, 79, 90);
	DropKind(IK3_BOOTS, 79, 90);
	DropKind(IK3_SHIELD, 79, 90);
	DropKind(IK3_BOW, 79, 90);
	DropKind(IK3_YOYO, 79, 90);
	DropKind(IK3_THSWD, 79, 90);
	DropKind(IK3_THAXE, 79, 90);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 0.1%


	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);


	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKROACHFL2
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 90);
	DropKind(IK3_AXE, 79, 90);
	DropKind(IK3_CHEERSTICK, 79, 90);
	DropKind(IK3_KNUCKLEHAMMER, 79, 90);
	DropKind(IK3_WAND, 79, 90);
	DropKind(IK3_STAFF, 79, 90);
	DropKind(IK3_HELMET, 79, 90);
	DropKind(IK3_SUIT, 79, 90);
	DropKind(IK3_GAUNTLET, 79, 90);
	DropKind(IK3_BOOTS, 79, 90);
	DropKind(IK3_SHIELD, 79, 90);
	DropKind(IK3_BOW, 79, 90);
	DropKind(IK3_YOYO, 79, 90);
	DropKind(IK3_THSWD, 79, 90);
	DropKind(IK3_THAXE, 79, 90);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_BREEZE, 50000000, 0, 1); // Element card1 0.1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKROACHFL3
{
	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 92);
	DropKind(IK3_AXE, 73, 92);
	DropKind(IK3_CHEERSTICK, 73, 92);
	DropKind(IK3_KNUCKLEHAMMER, 73, 92);
	DropKind(IK3_WAND, 73, 92);
	DropKind(IK3_STAFF, 73, 92);
	DropKind(IK3_HELMET, 73, 92);
	DropKind(IK3_SUIT, 73, 92);
	DropKind(IK3_GAUNTLET, 73, 92);
	DropKind(IK3_BOOTS, 73, 92);
	DropKind(IK3_SHIELD, 73, 92);
	DropKind(IK3_BOW, 73, 92);
	DropKind(IK3_YOYO, 73, 92);
	DropKind(IK3_THSWD, 73, 92);
	DropKind(IK3_THAXE, 73, 92);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_MAGMA, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_FLAME, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_TOUCH, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_CANDLE, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		        berserk 10 1.5              
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKROACHFL4
{
	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 92);
	DropKind(IK3_AXE, 73, 92);
	DropKind(IK3_CHEERSTICK, 73, 92);
	DropKind(IK3_KNUCKLEHAMMER, 73, 92);
	DropKind(IK3_WAND, 73, 92);
	DropKind(IK3_STAFF, 73, 92);
	DropKind(IK3_HELMET, 73, 92);
	DropKind(IK3_SUIT, 73, 92);
	DropKind(IK3_GAUNTLET, 73, 92);
	DropKind(IK3_BOOTS, 73, 92);
	DropKind(IK3_SHIELD, 73, 92);
	DropKind(IK3_BOW, 73, 92);
	DropKind(IK3_YOYO, 73, 92);
	DropKind(IK3_THSWD, 73, 92);
	DropKind(IK3_THAXE, 73, 92);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_VACCUM, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_STORM, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_CYCLON, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_GALE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_BREEZE, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		        berserk 10 1.5           
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKROACHFL5
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 89);
	DropKind(IK3_AXE, 79, 89);
	DropKind(IK3_CHEERSTICK, 79, 89);
	DropKind(IK3_KNUCKLEHAMMER, 79, 89);
	DropKind(IK3_WAND, 79, 89);
	DropKind(IK3_STAFF, 79, 89);
	DropKind(IK3_HELMET, 79, 89);
	DropKind(IK3_SUIT, 79, 89);
	DropKind(IK3_GAUNTLET, 79, 89);
	DropKind(IK3_BOOTS, 79, 89);
	DropKind(IK3_SHIELD, 79, 89);
	DropKind(IK3_BOW, 79, 89);
	DropKind(IK3_YOYO, 79, 89);
	DropKind(IK3_THSWD, 79, 89);
	DropKind(IK3_THAXE, 79, 89);
	
	DropItem(II_GEN_MAT_DIE_EIGHT, 750000, 0, 1); // Power dice3 0.025%
	DropItem(II_GEN_MAT_DIE_TEN, 750000, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_DIE_SIX, 1500000, 0, 1); // Power dice2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 3000000, 0, 1); // Power dice1 0.1%

	
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		       
		       evade 5   		              
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKROACHFL6
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 89);
	DropKind(IK3_AXE, 79, 89);
	DropKind(IK3_CHEERSTICK, 79, 89);
	DropKind(IK3_KNUCKLEHAMMER, 79, 89);
	DropKind(IK3_WAND, 79, 89);
	DropKind(IK3_STAFF, 79, 89);
	DropKind(IK3_HELMET, 79, 89);
	DropKind(IK3_SUIT, 79, 89);
	DropKind(IK3_GAUNTLET, 79, 89);
	DropKind(IK3_BOOTS, 79, 89);
	DropKind(IK3_SHIELD, 79, 89);
	DropKind(IK3_BOW, 79, 89);
	DropKind(IK3_YOYO, 79, 89);
	DropKind(IK3_THSWD, 79, 89);
	DropKind(IK3_THAXE, 79, 89);

	DropItem(II_GEN_MAT_DIE_EIGHT, 750000, 0, 1); // Power dice3 0.025%
	DropItem(II_GEN_MAT_DIE_TEN, 750000, 0, 1); // Power dice3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1500000, 0, 1); // Power dice2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 3000000, 0, 1); // Power dice1 0.1%


	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);


	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		       evade 5               
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKTRILLIPY1
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 91);
	DropKind(IK3_AXE, 79, 91);
	DropKind(IK3_CHEERSTICK, 79, 91);
	DropKind(IK3_KNUCKLEHAMMER, 79, 91);
	DropKind(IK3_WAND, 79, 91);
	DropKind(IK3_STAFF, 79, 91);
	DropKind(IK3_HELMET, 79, 91);
	DropKind(IK3_SUIT, 79, 91);
	DropKind(IK3_GAUNTLET, 79, 91);
	DropKind(IK3_BOOTS, 79, 91);
	DropKind(IK3_SHIELD, 79, 91);
	DropKind(IK3_BOW, 79, 91);
	DropKind(IK3_YOYO, 79, 91);
	DropKind(IK3_THSWD, 79, 91);
	DropKind(IK3_THAXE, 79, 91);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_DESERT, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_STONE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_SAND, 50000000, 0, 1); // Element card1 0.1%
	
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		        berserk 15 1.2     
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKTRILLIPY2
{

	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 94);
	DropKind(IK3_AXE, 73, 94);
	DropKind(IK3_CHEERSTICK, 73, 94);
	DropKind(IK3_KNUCKLEHAMMER, 73, 94);
	DropKind(IK3_WAND, 73, 94);
	DropKind(IK3_STAFF, 73, 94);
	DropKind(IK3_HELMET, 73, 94);
	DropKind(IK3_SUIT, 73, 94);
	DropKind(IK3_GAUNTLET, 73, 94);
	DropKind(IK3_BOOTS, 73, 94);
	DropKind(IK3_SHIELD, 73, 94);
	DropKind(IK3_BOW, 73, 94);
	DropKind(IK3_YOYO, 73, 94);
	DropKind(IK3_THSWD, 73, 94);
	DropKind(IK3_THAXE, 73, 94);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_EARTHQUAKE, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_DESERT, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_STONE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_SAND, 30000000, 0, 1); // Element card1 1%	

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {     
			berserk 20 1.5
			recovery 20 50 100 m                
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKTRILLIPY3
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 92);
	DropKind(IK3_AXE, 79, 92);
	DropKind(IK3_CHEERSTICK, 79, 92);
	DropKind(IK3_KNUCKLEHAMMER, 79, 92);
	DropKind(IK3_WAND, 79, 92);
	DropKind(IK3_STAFF, 79, 92);
	DropKind(IK3_HELMET, 79, 92);
	DropKind(IK3_SUIT, 79, 92);
	DropKind(IK3_GAUNTLET, 79, 92);
	DropKind(IK3_BOOTS, 79, 92);
	DropKind(IK3_SHIELD, 79, 92);
	DropKind(IK3_BOW, 79, 92);
	DropKind(IK3_YOYO, 79, 92);
	DropKind(IK3_THSWD, 79, 92);
	DropKind(IK3_THAXE, 79, 92);
	
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_CYCLON, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_GALE, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_BREEZE, 50000000, 0, 1); // Element card1 0.1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		     	berserk 15 1.2             
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKTRILLIPY4
{

	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 95);
	DropKind(IK3_AXE, 73, 95);
	DropKind(IK3_CHEERSTICK, 73, 95);
	DropKind(IK3_KNUCKLEHAMMER, 73, 95);
	DropKind(IK3_WAND, 73, 95);
	DropKind(IK3_STAFF, 73, 95);
	DropKind(IK3_HELMET, 73, 95);
	DropKind(IK3_SUIT, 73, 95);
	DropKind(IK3_GAUNTLET, 73, 95);
	DropKind(IK3_BOOTS, 73, 95);
	DropKind(IK3_SHIELD, 73, 95);
	DropKind(IK3_BOW, 73, 95);
	DropKind(IK3_YOYO, 73, 95);
	DropKind(IK3_THSWD, 73, 95);
	DropKind(IK3_THAXE, 73, 95);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_VACCUM, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_STORM, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_CYCLON, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_GALE, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_BREEZE, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {  
			berserk 20 1.5
			recovery 20 50 100 m                 
                    }

		#move
		    {
			
		    }	
   	}               

}
MI_DU_DKTRILLIPY5
{

	Maxitem = 2;
	DropGold(160, 206);
	DropKind(IK3_SWD, 79, 93);
	DropKind(IK3_AXE, 79, 93);
	DropKind(IK3_CHEERSTICK, 79, 93);
	DropKind(IK3_KNUCKLEHAMMER, 79, 93);
	DropKind(IK3_WAND, 79, 93);
	DropKind(IK3_STAFF, 79, 93);
	DropKind(IK3_HELMET, 79, 93);
	DropKind(IK3_SUIT, 79, 93);
	DropKind(IK3_GAUNTLET, 79, 93);
	DropKind(IK3_BOOTS, 79, 93);
	DropKind(IK3_SHIELD, 79, 93);
	DropKind(IK3_BOW, 79, 93);
	DropKind(IK3_YOYO, 79, 93);
	DropKind(IK3_THSWD, 79, 93);
	DropKind(IK3_THAXE, 79, 93);

	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.0125%
	DropItem(II_GEN_MAT_DIE_TEN, 2812500, 0, 1); // Power dice4 0.0125%
	DropItem(II_GEN_MAT_ELE_FLAME, 2812500, 0, 1); // Element card3 0.025%
	DropItem(II_GEN_MAT_DIE_SIX, 1000000, 0, 1); // Power dice2 0.025%
	DropItem(II_GEN_MAT_ELE_TOUCH, 3750000, 0, 1); // Element card2 0.05%
	DropItem(II_GEN_MAT_DIE_FOUR, 5000000, 0, 1); // Power dice1 0.05%
	DropItem(II_GEN_MAT_ELE_CANDLE, 50000000, 0, 1); // Element card1 0.1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		        berserk 15 1.2             
                    }
		#move
		    {
			
		    }	
   	}               
}
MI_DU_DKTRILLIPY6
{

	Maxitem = 5;
	DropGold(1500, 1852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 96);
	DropKind(IK3_AXE, 73, 96);
	DropKind(IK3_CHEERSTICK, 73, 96);
	DropKind(IK3_KNUCKLEHAMMER, 73, 96);
	DropKind(IK3_WAND, 73, 96);
	DropKind(IK3_STAFF, 73, 96);
	DropKind(IK3_HELMET, 73, 96);
	DropKind(IK3_SUIT, 73, 96);
	DropKind(IK3_GAUNTLET, 73, 96);
	DropKind(IK3_BOOTS, 73, 96);
	DropKind(IK3_SHIELD, 73, 96);
	DropKind(IK3_BOW, 73, 96);
	DropKind(IK3_YOYO, 73, 96);
	DropKind(IK3_THSWD, 73, 96);
	DropKind(IK3_THAXE, 73, 96);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_ELE_VOLCANO, 150000, 0, 1); // Element card5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_ELE_MAGMA, 300000, 0, 1); // Element card4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_ELE_FLAME, 7500000, 0, 1); // Element card3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_ELE_TOUCH, 15000000, 0, 1); // Element card2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%
	DropItem(II_GEN_MAT_ELE_CANDLE, 30000000, 0, 1); // Element card1 1%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);



	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {  
			berserk 20 1.5
			recovery 20 50 100 m               
                    }

		#move
		    {
			
		    }	
   	}               
}
MI_DU_DKKIMERADON1
{

	Maxitem = 2;
	DropGold(80, 116);
	DropKind(IK3_SWD, 79, 95);
	DropKind(IK3_AXE, 79, 95);
	DropKind(IK3_CHEERSTICK, 79, 95);
	DropKind(IK3_KNUCKLEHAMMER, 79, 95);
	DropKind(IK3_WAND, 79, 95);
	DropKind(IK3_STAFF, 79, 95);
	DropKind(IK3_HELMET, 79, 95);
	DropKind(IK3_SUIT, 79, 95);
	DropKind(IK3_GAUNTLET, 79, 95);
	DropKind(IK3_BOOTS, 79, 95);
	DropKind(IK3_SHIELD, 79, 95);
	DropKind(IK3_BOW, 79, 95);
	DropKind(IK3_YOYO, 79, 95);
	DropKind(IK3_THSWD, 79, 95);
	DropKind(IK3_THAXE, 79, 95);

	DropItem(II_GEN_MAT_DIE_TWELVE, 25000, 0, 1); // Power dice5 0.0025%
	DropItem(II_GEN_MAT_DIE_TEN, 150000, 0, 1); // Power dice4 0.005%
	DropItem(II_GEN_MAT_DIE_EIGHT, 1000000, 0, 1); // Power dice3 0.125%
	DropItem(II_GEN_MAT_DIE_SIX, 7500000, 0, 1); // Power dice2 0.25%
	DropItem(II_GEN_MAT_DIE_FOUR, 15000000, 0, 1); // Power dice1 0.5%

	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);




	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		                       
                    }

		#move
		    {
			
		    }	
   	}               
}
MI_DU_DKKIMERADON2
{

	Maxitem = 5;
	DropGold(588, 852);

	DropItem(II_GEN_JEW_RIN_STRRING04, 4166000, 0, 1);
	DropItem(II_GEN_JEW_RIN_INTRING04, 4166000, 0, 1);

	DropKind(IK3_SWD, 73, 97);
	DropKind(IK3_AXE, 73, 97);
	DropKind(IK3_CHEERSTICK, 73, 97);
	DropKind(IK3_KNUCKLEHAMMER, 73, 97);
	DropKind(IK3_WAND, 73, 97);
	DropKind(IK3_STAFF, 73, 97);
	DropKind(IK3_HELMET, 73, 97);
	DropKind(IK3_SUIT, 73, 97);
	DropKind(IK3_GAUNTLET, 73, 97);
	DropKind(IK3_BOOTS, 73, 97);
	DropKind(IK3_SHIELD, 73, 97);
	DropKind(IK3_BOW, 73, 97);
	DropKind(IK3_YOYO, 73, 97);
	DropKind(IK3_THSWD, 73, 97);
	DropKind(IK3_THAXE, 73, 97);
	DropItem(II_GEN_MAT_DIE_TWELVE, 150000, 0, 1); // Power dice5 0.005%
	DropItem(II_GEN_MAT_DIE_TEN, 300000, 0, 1); // Power dice4 0.01%
	DropItem(II_GEN_MAT_DIE_EIGHT, 7500000, 0, 1); // Power dice3 0.25%
	DropItem(II_GEN_MAT_DIE_SIX, 15000000, 0, 1); // Power dice2 0.5%
	DropItem(II_GEN_MAT_DIE_FOUR, 30000000, 0, 1); // Power dice1 1%
	DropItem(II_GEN_POT_DRI_VITAL800,  110000000, 0, 1);
	DropItem(II_GEN_REF_REF_EIGHTH, 420000000, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_COO_MEATSALAD, 1000000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);
	DropItem(II_GEN_FOO_ICE_ICECREAMCAKE, 600000001, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		        berserk 30 1.8
			recovery 20 50 100 m               
                    }

		#move
		    {
			
		    }	
   	}               
}
MI_DU_METEONYKER
{
	Maxitem = 8;

	DropItem(II_GEN_JEW_EAR_U_EARRING02, 6000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING03, 3000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING04, 15000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING05, 6000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING06, 3000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING07, 15000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING08, 6000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING09, 3000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING02, 6000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING03, 3000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING04, 15000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING05, 6000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING06, 3000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING07, 15000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING08, 6000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING09, 3000000, 0, 1);
        DropItem(II_ARM_ARM_SHI_RUKENSHIA, 300000000, 0, 1);         
        DropItem(II_ARM_ARM_SHI_TOWRIEN, 300000000, 0, 1);
        DropItem(II_ARM_ARM_SHI_TOEFFIN, 300000000, 0, 1);            
        DropItem(II_ARM_ARM_SHI_CATACOP, 300000000, 0, 1);
        DropItem(II_ARM_ARM_SHI_CATEPO, 300000000, 0, 1); 
	DropItem(II_WEA_SWO_SET01, 300000000, 0, 1);
	DropItem(II_WEA_AXE_SET01, 300000000, 0, 1);
	DropItem(II_WEA_CHE_SET01, 300000000, 0, 1);
	DropItem(II_WEA_WAN_SET01, 300000000, 0, 1);
	DropItem(II_WEA_STA_SET01, 300000000, 0, 1);
	DropItem(II_WEA_KNU_SET01, 300000000, 0, 1);
	DropItem(II_ARM_M_MER_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_M_MER_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_M_MER_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_M_MER_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_M_ASS_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_M_ASS_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_M_ASS_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_M_ASS_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_M_MAG_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_M_MAG_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_M_MAG_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_M_MAG_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_F_MER_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_F_MER_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_F_MER_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_F_MER_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_F_ASS_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_F_ASS_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_F_ASS_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_F_ASS_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_ARM_F_MAG_SET01HELMET, 80000000, 0, 1);
	DropItem(II_ARM_F_MAG_SET01SUIT, 50000000, 0, 1);
	DropItem(II_ARM_F_MAG_SET01GAUNTLET, 10000000, 0, 1);
	DropItem(II_ARM_F_MAG_SET01BOOTS, 10000000, 0, 1);
	DropItem(II_GEN_JEW_EAR_U_EARRING01, 3000000000, 0, 1);
	DropItem(II_GEN_JEW_RIN_U_RING01, 3000000000, 0, 1);

	m_nAttackFirstRange = 10;

	AI
	{
		#Scan
                    {
			scan
                    }

		#battle
		    {
		        berserk 50 2.0
			recovery 20 70 25 a           
                    }

		#move
		    {
			
		    }	
   	}               

}
// Event monster settings
MI_DEMIAN5
{
	Maxitem = 16;

	DropItem(II_GEN_REF_REF_TENTH, 3000000000, 0, 20);
	DropItem(II_GEN_POT_DRI_VITAL900, 3000000000, 0, 20);
	DropItem(II_GEN_MAG_TRI_NEWYEARBOMB, 3000000000, 0, 10);
	DropItem(II_GEN_MAG_TRI_FIRESHOWER, 3000000000, 0, 10);
	DropItem(II_GEN_MAG_TRI_SULNALBOMB, 3000000000, 0, 10);
	DropItem(II_GEN_MAG_TRI_GOODBYEBOMB, 3000000000, 0, 10);
	DropItem(II_GEN_MAG_TRI_HWFIREWORKS, 3000000000, 0, 10);
	DropItem(II_RID_RID_BOR_EVEINSHOVER, 2496000000, 0, 1);
	DropItem(II_RID_RID_BOR_LADOLF, 2496000000, 0, 1);
	DropItem(II_CHR_MAG_TRI_ANGELWING, 1248000000, 0, 1);
	DropItem(II_SYS_SYS_EVE_FBOX, 624000000, 0, 1);

	m_nAttackFirstRange = 8;
}
MI_KEAKOON5
{
	Maxitem = 16;

	DropItem(II_GEN_MAT_DIE_FOUR, 3000000000, 0, 1);
	DropItem(II_GEN_MAT_DIE_SIX, 3000000000, 0, 1);
	DropItem(II_GEN_MAT_DIE_EIGHT, 2640000000, 0, 1);
	DropItem(II_GEN_MAT_DIE_TEN, 2112000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_TOUCH, 2112000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_LAKE, 2112000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_VOLTAGE, 2112000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_STONE, 2112000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_GALE, 2112000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_MAGMA, 1056000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_FLOOD, 1056000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_THUNDER, 1056000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_MOUNTAIN, 1056000000, 0, 1);
	DropItem(II_GEN_MAT_ELE_STORM, 1056000000, 0, 1);
	DropItem(II_SYS_SYS_EVE_ACROGIFTBOX, 528000000, 0, 1);

	m_nAttackFirstRange = 8;
}
MI_MUFFRIN5
{
	Maxitem = 16;

	DropItem(II_GEN_FOO_INS_STARCANDY, 3000000000, 0, 30);
	DropItem(II_GEN_FOO_COO_SEAFOODPIZZA, 3000000000, 0, 30);
	DropItem(II_GEN_FOO_ICE_FRUITPUNCH, 3000000000, 0, 30);
	DropItem(II_GEN_FOO_PIL_YELLOW, 3000000000, 0, 10);
	DropItem(II_GEN_FOO_PIL_BLUE, 3000000000, 0, 10);
	DropItem(II_GEN_FOO_PIL_RED, 2496000000, 0, 10);
	DropItem(II_GEN_FOO_PIL_GOLD, 2496000000, 0, 10);
	DropItem(II_GEN_FOO_PIL_GRAY, 390000000, 0, 10);
	DropItem(II_GEN_FOO_COO_DDUKGUKHOT, 1248000000, 0, 5);
	DropItem(II_GEN_FOO_COO_DDUKGUKFRESH, 1248000000, 0, 5);
	DropItem(II_GEN_FOO_COO_DDUKGUKSWEET, 1248000000, 0, 5);
	DropItem(II_SYS_SYS_EVE_WHITEGIFTBOX, 624000000, 0, 1);

	m_nAttackFirstRange = 8;
}

MI_ZOMBIGER5
{

	Maxitem = 1;
	DropGold(537, 770);


	DropItem(II_SYS_SYS_EVE_SERVERGIFTBOX1, 3000000000, 0, 1);

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			KeepRangeattack 10
			evade 30            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}

MI_MRPUMPKIN5
{
	Maxitem = 1;
	DropGold(694, 1006);


	DropItem(II_SYS_SYS_EVE_SERVERGIFTBOX2, 3000000000, 0, 1);

	AI
	{
		#Scan
                    {
			scan
                    }
		#battle
		    {
			KeepRangeattack 10
			evade 30            
                    }
		#move
		    {
			loot d 5
		    }	
   	}               
}

// Entries below are unused; add new entries immediately above
MI_PUKEPUKE5
{
	Maxitem = 2;

	m_nAttackFirstRange = 8;
}

MI_BANG5
{
	Maxitem = 2;

	m_nAttackFirstRange = 8;
}

MI_ROCKMUSCLE5
{
	Maxitem = 2;

	m_nAttackFirstRange = 8;
}