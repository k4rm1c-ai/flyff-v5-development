#ifndef _PROPDAMAGE_
#	define _PROPDAMAGE_
#	ifdef __X0617_PROP

	namespace SAI79
	{
		// ************************************
		// * 타입 없음.	: 0
		// * 불   속성	: 1
		// * 물   속성	: 2
		// * 전기 속성	: 3
		// * 바람 속성	: 4
		// * 땅   속성	: 5
		// * 이   속성 타입을 ePropType로 설정
		// ************************************
		enum	ePropType 	{ NO_PROP = 0, FIRE, WATER, ELECTRICITY, WIND, EARTH, END_PROP };

		// ************************************
		// * 타입 없음.	: 0
		// * 일반 공격	: 1
		// * 매지션 스킬: 2
		// ************************************
		enum	eAttaType 	{ NO_ATTACK = 0, GENERAL, MAGICIAN_ATTACK, END_ATTA };
		
	} // namespace SAI79

#	endif//__X0617_PROP
#endif//_PROPDAMAGE_