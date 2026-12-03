#ifndef __PROJECTCMN_H__
#define	__PROJECTCMN_H__

#ifndef __DAISY

#define	MAX_OBJARRAY	8
#define	MAX_QUICKSLOT	21
#define	MAX_EQUIPMENT	18
#ifdef __INVENTORY_88_SLOTS
#define MAX_INVENTORY 88
#else
#define MAX_INVENTORY 42
#endif
#define MAX_GUILDBANK	42
#define	MAX_BANK	42
#define	MAX_REPAIR	16
#define	MAX_TRADE	25

#define	MAX_VENDITEM	30

#define	MAX_REPAIRINGITEM		25
#define	MAX_VENDORNAME	48
#define	MAX_STUFF	( MAX_INVENTORY + MAX_QUICKSLOT )
#define	MAX_EXPLPPOINT	41
#define	MAX_EXPSKILL	21
#define	MAX_EXPCHARACTER	201
#define	MAX_FXPCHARACTER	200
#define	MAX_CHARACTER_LIST	3 
#define	MAX_VENDOR_INVENTORY	100
#define	MAX_VENDOR_INVENTORY_TAB	4
#define	MAX_QUEST	100
#define	MAX_COMPLETE_QUEST	300 
#define MAX_PARTYLEVEL 10
#define MAX_ADDEXPPARTY 16
#ifdef __S0420
#define MAX_RENEWEVENT 8000
#define MAX_REALITEM 8 // �̺�Ʈ ��ǰ ������
#define MAX_EVENTREALITEM 4096
#endif // __S0420

#ifdef __Y0423
#define MAX_EXPJOBLEVEL 90
#endif

#define MAX_EXPCOMPANY	20


#define	ITEM_KIND_MAX	100

//*
#ifdef __X0617_PROP
#include "propdamage.h"
#endif
//*/

// __XITEM0914 ���ĺ��� �迭�� �ٲ�.
#define dwDestParam1	dwDestParam[0]
#define dwDestParam2	dwDestParam[1]
#define nAdjParamVal1	nAdjParamVal[0]
#define nAdjParamVal2	nAdjParamVal[1]
#define dwChgParamVal1	dwChgParamVal[0]
#define dwChgParamVal2	dwChgParamVal[1]

struct ObjProp
{
	DWORD	dwID;		// ������	
	TCHAR	szName[64];	// �ѱ۸�Ī 
	TCHAR	szNameEn[32];		// ������Ī	
	DWORD	dwType; 
	DWORD	dwAI;		// AIInterface
	DWORD	dwHP;
};

struct CtrlProp : ObjProp
{
	DWORD   dwCtrlKind1;
	DWORD   dwCtrlKind2;
#ifdef __YDUNGEON_TRIGGER
	DWORD   dwCtrlKind3;
#endif //__YDUNGEON_TRIGGER
	DWORD   dwSfxCtrl;
	DWORD   dwSndDamage;
	TCHAR	szCommand [128];
};

struct AddSkillProp
{
	DWORD	dwID;				// ������	
	DWORD	dwName;				// ��Ī
	DWORD	dwSkillLvl;			// ��ų����
	DWORD	dwAbilityMin;		// �ּҴɷ�
	DWORD	dwAbilityMax;	// �ִ�ɷ�
	DWORD	dwAttackSpeed;		// ���ݼӵ�
	DWORD	dwDmgShift;			// Ÿ�ݽ� �ݵ�
#ifdef __XSKILL1206
	DWORD	nProbability;		// �ߵ� Ȯ��
#else
	DWORD	dwGroggy;			// �׷�Ű
#endif
	DWORD	dwTaunt;			// Ÿ��Ʈ
	DWORD	dwDestParam[2];		// ������1
	DWORD	nAdjParamVal[2];	// ���밪1;
	DWORD	dwChgParamVal[2];		//���뺯ȭ��1
#ifdef __XITEM0914
	int		nDestData1[3];		// ���뵥��Ÿ3��, DestParam[0]�� �ش�.
#endif
#ifdef __XSKILL0425
	DWORD	dwActiveSkill;		// �ߵ� ����
	DWORD	dwActiveSkillRate;	// �ߵ� ���� Ȯ��.
#endif
	int		nReqMp;				//�ʿ�MP
	int		nReqFp;				//�ʿ�FP
	DWORD	dwSkillReady;		//��� �غ�ð�
//	DWORD	dwUseMotion;		//��� ���
	DWORD	dwSkillRange;		// ��� �����Ÿ�	
	DWORD	dwCircleTime;		//�����ð�
	DWORD   dwPainTime;         // ���� ���ؽð�
	DWORD	dwSkillTime;		//���ӽð�
#ifdef __11_MONTH_JOB_PRO
	int		nSkillCount;		// �߻�ü �߻� ����. ������ݷ� = �Ѱ��ݷ� / nSkillCount;
#endif

#ifdef __Y0603_SKILL_LVUP    
	DWORD   dwSkillExp;         //��ų ����ġ
#endif	

	DWORD	dwExp;				//�������ġ
	DWORD	dwComboSkillTime;	//�޺���ųŸ��
	AddSkillProp()
	{
		dwID = dwName = 0;
#ifdef __XSKILL1206
		nProbability = 0;
#else
		dwGroggy = 0;
#endif
		dwSkillLvl = dwAbilityMin = dwAbilityMax = dwAttackSpeed = dwDmgShift = dwTaunt = 0;
		dwDestParam[0] = dwDestParam[1] = nAdjParamVal[0] = nAdjParamVal[1] = dwChgParamVal[0] = dwChgParamVal[1] = 0;
		nReqMp = nReqFp = dwSkillReady = 0;
		dwCircleTime = dwSkillTime = dwExp = dwComboSkillTime = 0;
	}
};

struct PartySkillProp
{
	DWORD	dwID;				// ������	
	DWORD	dwName;				// ��Ī
	DWORD	dwSkillLvl;			// ��ų����
	DWORD	dwAbilityMin;		// �ּҴɷ�
	DWORD	dwAtkAbilityMax;	// �ִ�ɷ�
	DWORD	dwAttackSpeed;		// ���ݼӵ�
	DWORD	dwDmgShift;			// Ÿ�ݽ� �ݵ�
	DWORD	dwGroggy;			// �׷�Ű
	DWORD	dwTaunt;			// Ÿ��Ʈ
	DWORD	dwDestParam[2];		// ������1
	DWORD	nAdjParamVal[2];		// ���밪1;
	DWORD	dwChgParamVal[2];		//���뺯ȭ��1
	DWORD	dwReqMp;			//�ʿ�MP
	DWORD	dwReqFp;			//�ʿ�FP
	DWORD	dwSkillReady;		//��� �غ�ð�
	//	DWORD	dwUseMotion;		//��� ���
	DWORD	dwCircleTime;		//�����ð�
	DWORD	dwSkillTime;		//���ӽð�
	DWORD	dwExp;				//�������ġ
	DWORD	dwComboSkillTime;	//�޺���ųŸ��
	PartySkillProp()
	{
		dwID = dwName = 0;
		dwSkillLvl = dwAbilityMin = dwAtkAbilityMax = dwAttackSpeed = dwDmgShift = dwGroggy = dwTaunt = 0;
		dwDestParam[0] = dwDestParam[1] = nAdjParamVal[0] = nAdjParamVal[1] = dwChgParamVal[0] = dwChgParamVal[1] = 0;
		dwReqMp = dwReqFp = dwSkillReady = 0;
		dwCircleTime = dwSkillTime = dwExp = dwComboSkillTime = 0;
	}
};

#define		nCOLLECT_SPEED		dwLoadingTime		// IK3_COLLECT������ ä���ӵ��� ��
#define		nCOLLECT_MAX		nShellQuantity		// IK3_COLLECT������ ä����ũ��� ��.

struct ItemProp : CtrlProp
{
	DWORD	dwMotion;		// ���� 
	DWORD	dwNum;	// �⺻��������	
	DWORD	dwPackMax;	// �ִ��ħ����	
	DWORD	dwItemKind1;	// 1������������	
	DWORD	dwItemKind2;	// 2������������	
	DWORD	dwItemKind3;	// 3������������	
	DWORD	dwItemJob;	// �����������Ҽ� 
	BOOL	bPermanence;	// �Һ�Ұ�	
	DWORD	dwUseable;	// ������	
	DWORD	dwItemSex;	// ��뼺��	
	DWORD	dwWeight;		// ����	 
	DWORD	dwCost;	// ����	 
	DWORD	dwCash;	// ���ӸӴ�	
	DWORD	dwEndurance;	// ������	
	DWORD	dwRepairNumber;	// ����Ƚ��
	BOOL	bRepairUnable;	// �����Ұ���	
	BOOL	bJammed;	// ��������
	int		nLog;	// �α�
	int		nAbrasion;	// ������
	int		nHardness;	// �浵
	DWORD	dwHanded;		// �������	
	DWORD	dwHeelH;	// �� ���� (2005/05/23���� ī���� ��ġ ȸ�� ��)  
	DWORD	dwParts;	// ������ġ	
	DWORD	dwPartsub;	// ������ġ	
	DWORD	bPartsFile;	// �������� ��뿩�� 
	DWORD	dwExclusive;	// ���ŵ���ġ	
	DWORD	dwBasePartsIgnore;
	DWORD	dwItemLV;		// �����۷���	
	DWORD	dwAddLV;	// �߰����� 
	DWORD	dwItemRare;	// ��ͼ�	
	DWORD   dwShopAble;

	DWORD	dwSpeedPenalty;	// ���ݼӵ� ����	
	DWORD	dwLinkKindBullet;	// �ʿ� �Ҹ���� ������	
	DWORD	dwLinkKind;	// �ʿ� ����������
	DWORD	dwAbilityMin;		// �ּҴɷ�ġ - ���ݷ�, ����, ���� ��Ÿ��� 
	DWORD	dwAbilityMax;		// �ִ�ɷ�ġ - ���ݷ�, ����, ���� ��Ÿ��� 
	BOOL	bCharged;		
	
#ifdef __XITEM0914
	DWORD	dwSetItem;			// ��Ʈ������ �ĺ�.
#endif
	
#ifdef __X0617_PROP
	SAI79::ePropType	eItemType;
	short				wItemEatk;	// �Ӽ� ������( �� �Ӽ� Ÿ������ ���ݷ��� �����Ѵ�. )
#endif
	
#ifdef __NEWATTACK0922
	DWORD   dwParry;				// ȸ���� 
	DWORD   dwAtkRating;			// ������� �ʴ´�.(04/11/22����)
	DWORD   dwblockRating;			// ���� ��ġ 
#endif //__NEWATTACK0922
	
	int		nAddSkillMin;		// �ּ� �߰� ��ų
	int		nAddSkillMax;		// �ִ� �߰� ��ų.
//	DWORD	dwAtkStyleDmg;
	DWORD	dwAtkStyle;	// ���� ��Ÿ�� 
	DWORD	dwAtkType;	// Ÿ�ݹ��	
	DWORD	dwWeaponType;		// �������� 
	DWORD	dwItemAtkOrder1;	// ������1�����ݼ���
	DWORD	dwItemAtkOrder2;	// ������2�����ݼ���
	DWORD	dwItemAtkOrder3;	// ������3�����ݼ���
	DWORD	dwItemAtkOrder4;	// ������4�����ݼ���
	DWORD	dwItemMotion1;	// ������1�����ݵ���
	DWORD	dwItemMotion2;	// ������2�����ݵ���
	DWORD	dwItemMotion3;	// ������3�����ݵ���
	DWORD	dwItemMotion4;	// ������4�����ݵ���
    DWORD	tmContinuousPain;	// ���� ���� 
	int		nShellQuantity;	// �ִ���������	- IK�� ä�������϶��� �ִ� ä������ �ȴ�.
	DWORD	dwRecoil;		// �ݵ�	
	DWORD	dwCaliber;	// ����	
	DWORD	dwBarrageRate;	// ���߷�	
	DWORD	dwLoadingTime;	// �����ð�	- IK�� ä�������϶��� ä���ӵ�(�ɷ�)�� �ȴ�.
	LONG	nAdjHitRate;	// �߰����ݼ�����	
	LONG	nAdjSpellRate;	// �߰� ����������
#ifdef __XITEM0914
	FLOAT	fAttackSpeed;	// ���ݼӵ�	
#else
	DWORD	dwAttackSpeed;	// ���ݼӵ�	
#endif
	DWORD	dwDmgShift;	// Ÿ�ݽ� �ݵ�	
//	DWORD	dwGroggy;
//	DWORD	dwTaunt;
	DWORD	dwAttackRange;	// ���ݹ���	
#ifndef __XSKILL0806	
   	DWORD	dwConnaturalSkill;	// ������� 
#endif // not xSkill0806
#ifdef __XSKILL1206
	int		nProbability;	// ����Ȯ��
#else
	DWORD	dwAdjRoll;	// �߰�����ġ 
#endif
	
	DWORD	dwDestParam[2];		// ������1	
	LONG	nAdjParamVal[2];	// ���밪1	
	DWORD	dwChgParamVal[2];	// ���뺯ȭ��1	
#ifdef __XITEM0914
	int		nDestData1[3];		// ���뵥��Ÿ�� 3��, destParam1���� �ش��.
	DWORD	dwActiveSkill;		// �ߵ� ����
	DWORD	dwActiveSkillLv;
	DWORD	dwActiveSkillRate;	// �ߵ� ���� Ȯ��.
#endif
	DWORD	dwReqJob;
	DWORD	dwReqStr;		// �ʿ���	
	DWORD	dwReqSta;		// �ʿ�ü��	
	DWORD	dwReqDex;		// �ʿ��ø	
	DWORD	dwReqInt;		// �ʿ�����	
	DWORD	dwReqMp;	// �ʿ�MP	
	DWORD	dwReqFp;	// �ʿ�FP	
	DWORD	dwReqJobLV;
	DWORD	dwReqDisLV;

#ifdef __11_MONTH_JOB_PRO
	DWORD   dwReSkill1;
	DWORD   dwReSkillLevel1;
	DWORD   dwReSkill2;
	DWORD   dwReSkillLevel2;
	DWORD   dwBaseSkill;
#endif //__11_MONTH_JOB_PRO

	DWORD	dwSkillReadyType;
	DWORD	dwSkillReady;		// ��� �غ�ð�	
	DWORD	_dwSkillRange;		// ��� �����Ÿ�	
	DWORD	dwSfxElemental;
	DWORD	dwSfxObj;	// ������ ȿ�� ������Ʈ 
	DWORD	dwSfxObj2;	// ������ ȿ�� ������Ʈ 
#ifdef __XSKILL0806	
	DWORD	dwSfxObj3;	// �ߵ�ȿ��, Ÿ��
#endif // xSkill0806
#ifdef __11_MONTH_JOB_PRO
	DWORD	dwSfxObj4;	// ���ӵǴ� ȿ�� ����Ʈ.
#endif
#ifdef __XSKILL1206
	DWORD	dwSfxObj5;	// �ߵ�ȿ��, ������ 
#endif
	DWORD	dwUseMotion;	// ��� ���
	DWORD	dwCircleTime;		// �����ð� 
	DWORD	dwSkillTime;	// ���ӽð�	
	DWORD	dwExeChance;
//	DWORD	dwExeDetail;
	DWORD	dwExeTarget;
//	DWORD	dwSkillTarget;	// ��������	
	DWORD	dwUseChance;
	DWORD	dwSpellRegion;	// ���� ���� 
	DWORD	dwSpellType;	// �����Ӽ�	
	
	DWORD   dwReferStat1;
	DWORD   dwReferStat2;
	DWORD   dwReferTarget1;
	DWORD   dwReferTarget2;
	DWORD   dwReferValue1;
	DWORD   dwReferValue2;

	DWORD	dwSkillType;	// ����Ӽ�	
	DWORD	dwItemResistMagic;	// ���� ����
	

	int		nItemResistElecricity;
	int		nItemResistDark;
	int		nItemResistFire;
	int		nItemResistWind;
	int		nItemResistWater;
	int		nItemResistEarth;

	BOOL	bAmplification;	// ��������	
	BOOL	bFusion;	// ����ǻ��	
	LONG	nEvildoing;	// ����	
	BOOL	bGrow;	// ��������	
	BOOL	bCraft;	// �������� 
	DWORD	dwExpertLV;	
	DWORD	dwExpertMax;	// �ִ���÷��� 
	DWORD	dwSubDefine;
	DWORD	dwExp;	// �������ġ	
	DWORD	LVRatio;	// ��� ����ġ 
	DWORD	dwComboStyle;
	DWORD	dwComboSkillTime;
	DWORD	dwCardType;	// ī��Ÿ��	
	FLOAT	fFlightSpeed;	// ����������(�ӵ�)
	FLOAT	fFlightLRAngle;	// �¿� �� ����.
	FLOAT	fFlightTBAngle;	// ���� �� ����.
	DWORD	dwFlightLimit;	// �������ѷ���
	DWORD	dwFFuelReMax;   // ���࿬��������
	DWORD	dwFFuelSp;      // ���࿬��Һ�
	DWORD	dwAFuelReMax;   // ���ӿ���������
	DWORD   dwFuelRe;    // �Ѵ翬��������


	DWORD	dwLimitJob1;	// ��������1
	DWORD	dwLimitLevel1;	// ���ѷ���1
	DWORD	dwLimitJob2;	// ��������2
	DWORD	dwLimitLevel2;	// ���ѷ���2
	int		nReflect;		// ���÷��� �ɼ�.
	TCHAR	szCommand[128];	 // ������ 

	DWORD	dwSndAttack1;		// ȿ���� : ���� 1
	DWORD	dwSndAttack2;		// ȿ���� : ���� 2
	DWORD	dwSndAttack3;		// ȿ���� : ���� 3
	DWORD	dwSndAttack4;		// ȿ���� : ���� 4
	DWORD	dwSndDefense;		// ȿ���� : ���
	DWORD	dwSndHit    ;		// ȿ���� : ���
	DWORD	dwSndDamage ;	// ȿ���� : ���� 
	DWORD   dwSndClang  ;	// ȿ���� : ��鸲 

/*
	TCHAR	szSndAttack1[64];		// ȿ���� : ���� 1
	TCHAR	szSndAttack2[64];		// ȿ���� : ���� 2
	TCHAR	szSndAttack3[64];		// ȿ���� : ���� 3
	TCHAR	szSndAttack4[64];		// ȿ���� : ���� 4
	TCHAR	szSndDefense[64];		// ȿ���� : ���
	TCHAR	szSndHit[64];		// ȿ���� : ���
	TCHAR	szSndDamage[64];	// ȿ���� : ���� 
	TCHAR	szSndClang[64];	// ȿ���� : ��鸲 
	*/
    TCHAR	szIcon[64];	// ȿ���� : ���� 

#ifdef __V050322_CACHEQUEST
	DWORD dwQuestId;
	TCHAR szTextFileName[ 64 ];
#endif

	DWORD	GetCoolTime()  { return dwSkillReady; }

};


// ������ ���� factor ENUM
enum JOB_PROP_TYPE
{
	JOB_PROP_SWD,
	JOB_PROP_AXE,	
	JOB_PROP_STAFF,
	JOB_PROP_STICK,
	JOB_PROP_KNUCKLE,
	JOB_PROP_WAND,
	JOB_PROP_BLOCKING,
	JOB_PROP_YOYO,
	JOB_PROP_CRITICAL,
};

// ������ ���� ������Ƽ ( propJob.inc���� �о���� )
struct JobProp
{
	float	fAttackSpeed;			//���� 
	float	fFactorMaxHP;			//�ִ� HP ��꿡 ���Ǵ� factor
	float	fFactorMaxMP;			//�ִ� MP ��꿡 ���Ǵ� factor
	float	fFactorMaxFP;			//�ִ� FP ��꿡 ���Ǵ� factor
	float   fFactorDef;				//���� ���� ��꿡 ���Ǵ� factor
	float	fFactorHPRecovery;		//HPȸ�� factor
	float	fFactorMPRecovery;		//MPȸ�� factor
	float	fFactorFPRecovery;		//FPȸ�� factor
	float	fMeleeSWD;				//WT_MELEE_SWD�� ATK factor
	float	fMeleeAXE;				//WT_MELEE_AXE�� ATK factor
	float   fMeleeSTAFF; 			//WT_MELEE_STAFF�� ATK factor
	float   fMeleeSTICK;			//WT_MELEE_STICK�� ATK factor
	float   fMeleeKNUCKLE;			//WT_MELEE_KNUCKLE�� ATK factor
	float   fMagicWAND;				//WT_MAGIC_WAND�� ATK factor 
	float   fBlocking;				//����ŷ factor
	float	fMeleeYOYO;				//����� ATK factor 
	float   fCritical;				//ũ��Ƽ�� ó��
};

typedef	struct	tagRANDOM_ITEM
{
	BYTE	m_lpQuestFlagArray[ITEM_KIND_MAX / 8 + 1];

	void	SetItemKind( int nItemKind,BOOL bBool );
	BOOL	IsItemKind( int nItemKind );

	BYTE	m_nTotalNum;	// �߻� ������ ���� 
	BYTE	m_nUniqueMax;	// ����ũ ������ �ִ� 
	BYTE	m_nUniqueMin;	// ����ũ ������ �ּ�  
	WORD	m_nGoldMax;		// ��� �ƽ� 
	WORD	m_nAmmoMax;		// �Ѿ� �ƽ� 
	WORD	m_nDartMax;		// ǥâ �ƽ� 
	WORD	m_nGoldMin;		// ��� �ƽ� 
	WORD	m_nAmmoMin;	// �Ѿ� �ƽ� 
	WORD	m_nDartMin;	// ǥâ �ƽ� 
}
RANDOM_ITEM,* LPRANDOM_ITEM;

/*----------------------------------------------------------------------------------------------------*/
enum DROPTYPE
{
	DROPTYPE_NORMAL,
	DROPTYPE_SEED,
};

typedef struct	tagDROPITEM
{
	DROPTYPE	dtType;
	DWORD	dwIndex;
	DWORD	dwProbability;
	DWORD	dwLevel;
	DWORD	dwNumber;
	DWORD	dwNumber2;	// Min, Max�� Max�� ��.
//#ifdef __DROPEVENT0318
//	DWORD	dwMinLevel;
//	DWORD	dwMaxLevel;
//#endif	// __DROPEVENT0318
}
DROPITEM,	*LPDROPITEM;

typedef	struct	tagDROPKIND
{
	DWORD	dwIK3;
	short	nMinUniq;
	short	nMaxUniq;
}
DROPKIND,	*LPDROPKIND;

typedef	struct	tagQUESTITEM
{
	DWORD	dwQuest;
	DWORD   dwState;
	DWORD	dwIndex;
	DWORD	dwProbability;
	DWORD	dwNumber; 
}
QUESTITEM,	*PQUESTITEM;

typedef struct tagEVENTITEM
{
	DWORD	dwIndex;
	DWORD	dwPrabability;
}
EVENTITEM,	*PEVENTITEM;

#define	MAX_DROPITEM	128 // Includes base drops, gold and active event additions.
#define MAX_QUESTITEM	16

#ifdef __DROPEVENT0201
#define	MAX_DROPKIND	80
#else	// __DROPEVENT0201
#define	MAX_DROPKIND	64
#endif	// __DROPEVENT0201

class CDropItemGenerator
{
private:
	DWORD	m_dwSize;
	DROPITEM	m_lpDropItem[MAX_DROPITEM];
public:
	DWORD	m_dwMax;
public:
//	Contructions
	CDropItemGenerator()
		{	m_dwSize	= m_dwMax	= 0;	}
	~CDropItemGenerator()	{}
//	Operations
	BOOL	AddTail( CONST DROPITEM & rDropItem );
	DWORD	GetSize( void )	{	return m_dwSize;	}
	DROPITEM*	GetAt( int nIndex, BOOL bUniqueMode, BOOL fProbability = FALSE );
};

class CDropKindGenerator
{
private:
	int		m_nSize;
	DROPKIND	m_aDropKind[MAX_DROPKIND];
public:
//	Contructions
	CDropKindGenerator()
		{	m_nSize	= 0;	}
	~CDropKindGenerator()	{}
//	Operations
	void	AddTail( const DROPKIND & rDropKind );	// memcpy
	int		GetSize( void )		{	return m_nSize;	}
	LPDROPKIND	GetAt( int nIndex );
};

class CQuestItemGenerator
{
private:
	u_long	m_uSize;
	QUESTITEM	m_pQuestItem[MAX_QUESTITEM];
public:
	CQuestItemGenerator()
		{	m_uSize	= 0;	}
	~CQuestItemGenerator()	{}
	void	AddTail( const QUESTITEM & rQuestItem );
	u_long	GetSize( void )	{	return m_uSize;	}
	QUESTITEM*	GetAt( int nIndex );
};
/*----------------------------------------------------------------------------------------------------*/

struct MoverProp : CtrlProp
{
	DWORD	dwStr;	// ��,                  
	DWORD	dwSta;	// ü��,
	DWORD	dwDex;	// ��ø,
	DWORD	dwInt;	// ����,
#ifdef __NEWATTACK0922
	DWORD	dwHR;
	DWORD   dwER;
#endif //__NEWATTACK0922
	DWORD	dwRace;		// ����,
	DWORD	dwBelligerence;		// ȣ����,
	DWORD	dwGender;	// ����,
	DWORD	dwLevel;	// ����,
	DWORD	dwFlightLevel;	// ���෹��
	DWORD	dwSize;		// ũ��,
	DWORD   dwClass;
	BOOL	bIfParts;	// ������?
	int		nChaotic;	// ���۳� ���̳ʽ�/ ������ �÷���
#ifdef __S1108_BACK_END_SYSTEM
	DWORD	dwUseable;	// ��� ĳ����,
#else // __S1108_BACK_END_SYSTEM
	DWORD	dwDefExtent;	// ��� ĳ����,
#endif // __S1108_BACK_END_SYSTEM
	DWORD	dwActionRadius;		// �����ൿ����,
	DWORD	dwAtkMin;	// �ּ�Ÿ��ġ,
	DWORD	dwAtkMax;	// �ִ�Ÿ��ġ,
	DWORD	dwAtk1;
	DWORD	dwAtk2;
	DWORD	dwAtk3;
	DWORD	dwAtk4;		// dwHorizontalRate�� �̰ɷ� �ٲ�.
	DWORD	dwVerticalRate;		// ���κ���,
	DWORD	dwDiagonalRate;		// �缱����,
	DWORD	dwThrustRate;	// ������,

	DWORD	dwChestRate;
	DWORD	dwHeadRate;  
	DWORD	dwArmRate;
	DWORD	dwLegRate;

	DWORD	dwAttackSpeed;	// ���ݼӵ�,
	DWORD	dwReAttackDelay;
	DWORD	dwAddHp;		// ,
#ifdef __X1014_PROP
	DWORD	dwAddMp;		// ,
#endif
	DWORD	dwNaturalArmor;	// �ڿ����� 
	int		nAbrasion;	// ����
	int		nHardness;	// �浵
	DWORD	dwAdjAtkDelay;	// �߰����ݼӵ�����,

#ifdef __X0617_PROP
	SAI79::ePropType	eElementType;
	short				wElementAtk;		// �Ӽ� ������( �� �Ӽ� Ÿ������ ���ݷ��� �����Ѵ�. )
#endif

//	DWORD	dwBloodColor;	// �ǻ�,
	DWORD	dwHideLevel;	// ���� �Ⱥ��̴³��̳�..
	FLOAT	fSpeed;	// �̵��ӵ�,
	DWORD	dwShelter;	// ��������,
	DWORD	dwFlying;	// ��������,
	DWORD	dwJumpIng;	// ���̶ٱ� 
	DWORD	dwAirJump;	// �ָ��ٱ�
	DWORD	bTaming;	// �������� 
	DWORD	dwResisMgic;	//�������� 

	

	int		nResistElecricity;
	int		nResistDark;
	int		nResistFire;
	int		nResistWind;
	int		nResistWater;
	int		nResistEarth;
	
	DWORD	dwCash;		// �����ݾ�
	DWORD	dwSourceMaterial;	// �������
	DWORD	dwMaterialAmount;	// ����
	DWORD	dwCohesion;	// ���������
	DWORD	dwHoldingTime;	// ��ü�����ð�
	DWORD	dwCorrectionValue;	// �����ۻ���������
	EXPINTEGER	nExpValue;
	int		nFxpValue;		// �������ġ.
	DWORD	nBodyState;		// ������,
	DWORD	dwAddAbility;	// �߰��ɷ�,
	DWORD	bKillable;	// ��������,

	DWORD	dwVirtItem[3];
	DWORD	bVirtType[3]; 

	//TCHAR	szSndAttack[64];	// ȿ���� : ���� 
	//TCHAR	szSndDamage[64];	// ȿ���� : ����
	//TCHAR	szSndDie[64];	// ȿ���� : ���� 
	//TCHAR	szSndRoar[64];	// ȿ���� : ���¢�� 

	DWORD   dwSndAtk1  ;
	DWORD   dwSndAtk2  ;
	DWORD   dwSndDie1  ;
	DWORD   dwSndDie2  ;
	DWORD   dwSndDmg1  ;
	DWORD   dwSndDmg2  ;
	DWORD   dwSndDmg3  ;
	DWORD   dwSndIdle1 ;
	DWORD   dwSndIdle2 ;

	/*
	TCHAR   szSndAttack [ 64 ];
	TCHAR   szSndAtk2 [ 64 ];
	TCHAR   szSndDie  [ 64 ];
	TCHAR   szSndDie2 [ 64 ];
	TCHAR   szSndDamage[ 64 ];
	TCHAR   szSndDmg2 [ 64 ];
	TCHAR   szSndDmg3 [ 64 ];
	TCHAR   szSndRoar [ 64 ];
	TCHAR   szSndIdle2[ 64 ];
	*/

	// new
	short   m_nEvasionHP;
	short	m_nEvasionSec;

	short   m_nRunawayHP          ; // HP�� 10 ���ϸ� ���� 

#ifndef __VAISETCALLHELPER
	short   m_nRunawayHelperIdx   ; // ����ĥ �� ������ ��û�� ���� idx
	short   m_nRunawayHelperNum   ; // HP�� 10 ���ϸ� ���� 
	short   m_bRunawayHelperParty ; // HP�� 10 ���ϸ� ���� 
#endif	
	short   m_nCallHelperMax       ; // �� ���� 
	short   m_nCallHP              ; // �����û�ϱ� ���� HP
	short   m_nCallHelperIdx  [ 5 ]; // �����û�ϱ� Id
	short   m_nCallHelperNum  [ 5 ]; // �����û�ϱ� Id
	short   m_bCallHelperParty[ 5 ]; // �����û�ϱ� Id

	//DWORD	m_nRunawayHP;
	//DWORD	m_bRunawayToHelper;
	//DWORD	m_nCallHelperHP;
	//DWORD	m_nCallHelperSec;
	//DWORD	m_nCallHelperId;
	short   m_dwAttackMoveDelay;
	short   m_dwRunawayDelay;
	short   m_bPartyAttack;
	short   m_nHelperNum;

#ifdef __XAI1013
	int		m_nScanJob;		// Ÿ���� �˻��Ҷ� Ư�� �������� �˻��ϴ°�. 0 �̸� ALL
	// �������ǵ��� ��Ʈ���� �������� �����Ǿ� ������ ����.
	int		m_nHPCond;		// Ÿ���� hp% �����϶� ������ ��.
	int		m_nLvCond;		// Ÿ�ٰ� �������Ͽ� ������ ������ ��.
	int		m_nRecvCondMe;	// ȸ�� ����.  ��hp�� ��%���Ϸ� ����������?
	int		m_nRecvCondHow;	// ȸ���Ҷ� ȸ���� �� %����
	int		m_nRecvCondMP;	// ȸ���Ҷ� MP�Ҹ� %����
	BYTE	m_bMeleeAttack;	// ���� ���� AI�� �ִ°�?
	BYTE	m_bRecvCondWho;	// ������ ġ���Ҳ���. 0:�����ȵ� 1:�ٸ��� 2:�� 3:���.
	BYTE	m_bRecvCond;	// ġ���ϳ�? 0:ġ����� 1:�����߿��� ġ���� 2:����/������ ��� ġ��
	BYTE	m_bHelpWho;		// �����û�� - 0:�θ������� 1:�ƹ���  2:����������.
	BYTE	m_bRangeAttack[ MAX_JOB ];		// �� ������ ���Ÿ� ���� �Ÿ�.
	int		m_nSummProb;	// ��ȯ Ȯ�� : 0�̸� ��ȯ�ɷ� ����.
	int		m_nSummNum;		// �ѹ��� ����� ��ȯ�ϳ�.
	int		m_nSummID;		// � ����?
	int		m_nHelpRangeMul;	// �����û �Ÿ�. �þ��� ���
	DWORD	m_tmUnitHelp;			// ���� Ÿ�̸�.
	int		m_nBerserkHP;		// ����Ŀ�� �Ǳ� ���� HP%
	float	m_fBerserkDmgMul;	// ����Ŀ�� �Ǿ����� ������ ���.
	int		m_nLoot;			// ���ø��ΰ�.
	int		m_nLootProb;		// ���� Ȯ��
#ifdef __V050324_AISCAN
	DWORD   m_dwScanQuestId; 
	DWORD   m_dwScanItemIdx; 
#endif
	
#ifdef __NPP_050308
	int		m_nScanChao;		// ī��, ��ī�� �˻�
#endif //__NPP_050308
	
#endif // xAI1013

#ifdef __S1108_BACK_END_SYSTEM
	float	m_fHitPoint_Rate;		// ���� �ִ� HP�� // dwAddHp * m_nHitPoint_Rate
	float	m_fAttackPower_Rate;	// ���� �ִ� ���ݷ� // dwAtkMin * m_nAttackPower_Rate
	float	m_fDefence_Rate;		// ���� �ִ� ���� // dwAddHp * m_nDefence_Rate
	float	m_fExp_Rate;			// ���� �ִ� ����ġ�� // dwAddHp * m_nExp_Rate
	float	m_fItemDrop_Rate;		// ���� �ִ� ������ ��ӷ� // dwAddHp * m_nItemDrop_Rate
	float	m_fPenya_Rate;			// ���� �ִ� ��ķ� // dwAddHp * m_nPenya_Rate
	BOOL	m_bRate;
#endif // __S1108_BACK_END_SYSTEM

	
	short	m_nAttackItemNear;
	short	m_nAttackItemFar;
	short	m_nAttackItem1;
	short	m_nAttackItem2;
	short	m_nAttackItem3;
	short	m_nAttackItem4;

	short	m_nAttackItemSec;
	short	m_nMagicReflection;
	short	m_nImmortality;
	BOOL 	m_bBlow;
	short	m_nChangeTargetRand;

	short   m_nAttackFirstRange;
	RANDOM_ITEM		m_randomItem  ;
	CDropItemGenerator	m_DropItemGenerator;
	CQuestItemGenerator		m_QuestItemGenerator;
	CDropKindGenerator	m_DropKindGenerator;
};

typedef	struct	tagBeginItem
{
	DWORD	dwItemType;
	DWORD	dwItemId;
	DWORD	dwNum;
}
BEGINITEM, *LPBEGINITEM; 

#define MAX_BEGINEQUIP  10
#define MAX_BEGINITEM   42 //20 
#define MAX_JOBITEM     10 

typedef struct tagJOBITEM
{
	DWORD adwMale[ MAX_BEGINEQUIP ][ 2 ];
	BEGINITEM beginItem[ MAX_BEGINITEM ];

} JOBITEM,* LPJOBITEM;

#define	MAX_BEGINPOS	16

typedef	struct tagBEGINPOSARR
{
	u_long	uSize;
	D3DXVECTOR3 avPos[MAX_BEGINPOS];
}
BEGINPOSARR, *LPBEGINPOSARR;

#ifdef __J0103
typedef	struct	_ExpCompany
{
	int		nExp;
	int		nPenya;
	int		cbMax;
}
ExpCompany, *PExpCompany;
#define	MAX_COMPANYLEVEL	25
#endif	// __J0103

#define TASKBAR_TOP    0
#define TASKBAR_BOTTOM 1
#define TASKBAR_LEFT   2
#define TASKBAR_RIGHT  3

// short cut
#define MAX_SLOT_APPLET 18
#define MAX_SLOT_ITEM   9
#define MAX_SLOT_QUEUE  5 
#define	MAX_SLOT_ITEM_COUNT		4

#endif // __DAISY

#define	SHORTCUT_NONE    0
#define	SHORTCUT_ETC     1
#define	SHORTCUT_APPLET  2
#define	SHORTCUT_MOTION  3
#define	SHORTCUT_SCRIPT  4
#define	SHORTCUT_ITEM    5
//#define	SHORTCUT_CARD    5
//#define	SHORTCUT_JACKBOX 6
#define	SHORTCUT_SKILL   6
#define SHORTCUT_OBJECT  7
#define SHORTCUT_CHAT    8
#define SHORTCUT_SKILLFUN 9
#define SHORTCUT_EMOTICON 10


class CWndBase;
typedef struct tagSHORTCUT
{
#if defined ( __CLIENT ) || defined(__DAISY )
	CWndBase* m_pFromWnd   ;
	CTexture* m_pTexture   ;
#endif	// __CLIENT
	DWORD     m_dwShortcut ; 
	DWORD     m_dwId       ; 
	DWORD     m_dwType     ; 
	DWORD     m_dwIndex    ; 
	DWORD     m_dwUserId   ; 
	DWORD     m_dwData     ; 
#ifdef __DAISY
	TCHAR     m_szString[128]; // daisy�� ���� ���� ������
#else
	TCHAR     m_szString[MAX_SHORTCUT_STRING]; // SHORTCUT_CHAT�� ��� ����.
#endif
	BOOL IsEmpty() { return m_dwShortcut == SHORTCUT_NONE; }
	void Empty() { m_dwShortcut = SHORTCUT_NONE; }
} SHORTCUT,* LPSHORTCUT;

typedef struct tagEXPPARTY
{
	DWORD	Exp;
	DWORD	Point;
}
EXPPARTY, *LPEXPPARTY;

#ifdef __S0420
typedef struct tagRENEWEVENT
{
//	CTime	StartTime;
//	CTime	EndTime;
	int		nLevel;
	DWORD	dwItemId;
	TCHAR	strItemName[64];
	float	fPercent;
}
RENEWEVENT, *LPRENEWEVENT;

typedef struct tagRENEWEVENTITEM
{
#ifdef __S0517
	CTime	EndTime;
#else // __S0517
	TCHAR strTime[32];
#endif // __S0517
	int nLevel;
	int	nRealitem[ MAX_REALITEM ];
	int nRealitemCount[ MAX_REALITEM ];
	int nSendRealitemCount[ MAX_REALITEM ];
	int nPercent[ MAX_REALITEM ];
	int nNextIndex;
}
RENEWEVENTITEM, *LPRENEWEVENTITEM;
#endif // __S0420

#ifdef __AEONCRM
struct QuestState
{
	//WORD  m_wItem;
	//WORD  m_wMonster;
	//WORD  m_wGenItemRate;
	//WORD  m_wGenItemNum;
	TCHAR m_szDesc[ 256 ];
	TCHAR m_szCond[ 256 ];
	TCHAR m_szStatus[ 256 ];
};
struct QuestProp
{
	WORD	m_wId;
	TCHAR	m_szTitle[ 64 ];
	TCHAR	m_szNpcName[ 32 ];
	TCHAR	m_szLinkChar[ 64 ];
	WORD	m_nHeadQuest;
	CHAR	m_nQuestType;
	bool	m_bNoRemove; // TRUE�� ��� ���� �Ұ� 
	int		m_nTime;
	// ���� - ���� 
#ifndef __V050322_CACHEQUEST
//{{AFX
	int		m_nParam1;
	int		m_nParam2;
	int		m_nParam3;
	int		m_nParam4;
	int		m_nBeginCondPreviousQuest;
	int		m_nBeginCondJob[ MAX_JOB ];
	int		m_nBeginCondJobNum;
	int		m_nBeginCondLevelMax;
	int		m_nBeginCondLevelMin;
	int		m_nBeginCondGroup;
	int		m_nBeginCondGroupNum;
	int		m_nBeginCondItem1;
	int		m_nBeginCondItem2;
	int		m_nBeginCondItem3;
	int		m_nBeginCondItemNum1;
	int		m_nBeginCondItemNum2;
	int		m_nBeginCondItemNum3;
	// ���� - �߰� 
	int		m_nBeginAddItem1;
	int		m_nBeginAddItem2;
	int		m_nBeginAddItem3;
	int		m_nBeginAddItemNum1;
	int		m_nBeginAddItemNum2;
	int		m_nBeginAddItemNum3;
	int		m_nBeginAddGold;
	// ���� - ����  
	int		m_nEndCondItem1;
	int		m_nEndCondItem2;
	int		m_nEndCondItem3;
	int		m_nEndCondItemNum1;
	int		m_nEndCondItemNum2;
	int		m_nEndCondItemNum3;
	// ���� - ���� 
	int		m_nEndRemoveItem1;
	int		m_nEndRemoveItem2;
	int		m_nEndRemoveItem3;
	int		m_nEndRemoveItemNum1;
	int		m_nEndRemoveItemNum2;
	int		m_nEndRemoveItemNum3;
	int		m_nEndRemoveGold;
//}}AFX
#else // __V050322_CACHEQUEST 
	int		m_nParam[ 4 ];

	int		m_nBeginCondPreviousQuest;
	int		m_nBeginCondJob[ MAX_JOB ];
	int		m_nBeginCondJobNum;
	int		m_nBeginCondLevelMax;
	int		m_nBeginCondLevelMin;
	int		m_nBeginCondGroup;
	int		m_nBeginCondGroupNum;
	int  	m_nBeginCondItemIdx[ 4 ];
	int		m_nBeginCondItemNum[ 4 ];
	// ���� - �߰� 
	int  	m_nBeginAddItemIdx[ 4 ];
	int		m_nBeginAddItemNum[ 4 ];
	int		m_nBeginAddGold;
	// ���� - ����  
	int     m_nEndCondLimitTime; //  ����Ʈ ���� ���� �ð� 
	int		m_nEndCondItemIdx[ 4 ];
	int		m_nEndCondItemNum[ 4 ];
	int     m_nEndCondKillNPCIdx[ 2 ]; // �׿����� NPC �ε��� - �� 2�� 
	int     m_nEndCondKillNPCNum[ 2 ]; // �׿����� NPC ���� - �� 2��    
	DWORD   m_dwEndCondPatrolWorld; // �����ؾߵ� �� 
	CRect   m_rectEndCondPatrol; // �����ؾߵ� ��� ���� 
	CHAR    m_szEndCondCharacter[64]; // ����Ʈ�� �ϼ��� �Ǵ��� ĳ���� Ű(NULL�̸� �ڽ�)
	// ���� - ���� 
	int		m_nEndRemoveItemIdx[ 4 ];
	int		m_nEndRemoveItemNum[ 4 ];
	int		m_nEndRemoveGold;
#endif // __V050322_CACHEQUEST
	// ���� -���� 
	int		m_nRewardItemIdx;
	int		m_nRewardItemMin;
	int		m_nRewardItemMax;
	int		m_nRewardGoldMin;
	int		m_nRewardGoldMax;
	int		m_nRewardExpMin;
	int		m_nRewardExpMax;

	CHAR*		m_apQuestDialog[ 32 ];
	QuestState	m_questState[ 16 ];
};
#endif // __AEONCRM

typedef struct tagExpCharacter
{
	EXPINTEGER	nExp1;
	EXPINTEGER	nExp2;
	DWORD dwLPPoint;
	EXPINTEGER	nLimitExp;
}
EXPCHARACTER, *LPEXPCHARACTER;

#endif	// __PROJECTCMN_H__