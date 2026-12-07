// 1.0 is the default
// 2.0 is twice the default
// 0.5 is one half

// itemDropRate = 1.0 // Item drop rate
// goldDropRate = 1.0 // Penya drop rate
// monsterExpRate = 1.0 // Monster experience rate
// monsterHitRate = 1.0 // Monster hit rate (monster attack power)

// File location: resource\constant.inc
// Constant.txt is a WorldServer script; restart WorldServer after changing it.

// Administrator commands: the same values can be changed in game. Press Enter without a rate to show the current value.

// English commands
// ItemDropRade [rate]
// GoldDropRade [rate]
// MonsterExpRate [rate]
// MonsterHitRate [rate]

// Korean commands (translated descriptions below, not literal command aliases)
// Item drop rate [rate]
// Gold drop rate [rate]
// Monster experience rate [rate]
// Monster hit rate [rate]

//----------------------------------------------------------------------------------------------------// 
lang LANG_KOR // Language settings; applies to the Korean version below
{
  formula 
  {
    itemDropRate = 1.0 
    goldDropRate = 1.0 
    monsterExpRate = 1.0 
    monsterHitRate = 1.0
  }
  test
  {
    itemDropRate = 4.0 
    goldDropRate = 4.0 
    monsterExpRate = 4.0 
    monsterHitRate = 1.0
  }
}
//----------------------------------------------------------------------------------------------------// 
lang LANG_JAP // Japanese difficulty settings. Japanese staff should edit only this section; future Korean patches may overwrite it, so report finalized values to the Korean team.
{
  formula 
  {
    itemDropRate = 1.0 // Item drop rate: 1.0 default, 2.0 double, 3.0 triple; same rule below. Higher values increase drop rate.
    goldDropRate = 1.0 // Penya drop rate: higher values increase Penya drops.
    monsterExpRate = 1.0 // Monster experience rate: higher values increase experience awarded.
    monsterHitRate = 1.0 // Monster hit rate (attack power): higher values increase monster attack power.
  }
}
//----------------------------------------------------------------------------------------------------// 
lang LANG_CHI // Language settings; applies to the Korean version below
{
  formula 
  {
    itemDropRate = 1.0 
    goldDropRate = 1.0 
    monsterExpRate = 0.9 
    monsterHitRate = 1.0
  }
  test
  {
    itemDropRate = 1.0 
    goldDropRate = 1.0 
    monsterExpRate = 0.9 
    monsterHitRate = 1.0
  }
}
// English beta defaults. Edit formula values and restart WorldServer.
lang LANG_ENG
{
  formula
  {
    itemDropRate = 1.0
    goldDropRate = 1.0
    monsterExpRate = 1.0
    monsterHitRate = 1.0
    skillExpRate = 1.0
  }
  test
  {
    itemDropRate = 1.0
    goldDropRate = 1.0
    monsterExpRate = 1.0
    monsterHitRate = 1.0
    skillExpRate = 1.0
  }
}
