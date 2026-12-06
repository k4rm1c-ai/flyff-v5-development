#ifndef __VERSION_COMMON__
#define __VERSION_COMMON__

//Merged Version common file

// Fashion equipment slots 26-30 are serialized across client and servers.
// Deploy this paired with the 88+31 inventory row migration.
#define __YPARTS_EX

//Additions
	#define		__V050524_QUESTEMOTICON		// 캐쉬 퀘스트 개선 
#define     __V050527_BUGFIX_CHATLOCK
#define     __VFILEOPEN_20050215
#define		__GUILDVOTE					// 길드 투표 
#define		__S1011_PING				// Login, Neuz
#define		__S1005_PARTY_MAP			// World, Neuz
// ata2k
#define		__YNOTICE_UNI1026			//공지사항 유니코드 지원
#define		__YGUIDE_BUG_FIX			// 가이드 버그픽스 - 클라
//	#define		__YDEBUG
#define		__YWALK_SOUND				// 발자국소리 히트포인트로 빼기 - 클라
#define		__YSMOOTH_OBJ				// 부드럽게 생성 - 클라
#define		__X1006						// 서버선택화면에서 "Full"메시지 다국어화
#define		__XEFFECT1006				// 아이템 이펙트 바뀜. 물,바람,땅 속성 이펙트추가. - 클라/월드
#define		__KEEP_ALIVE1116
#define		__INSTANCE_DUNGEON
#define		__SHOPINVENTORY1201			// 클라/월드
#define		__S1201_NEW_SM_CODE			// Neuz, World, Trans, Core
#define		__S0114_RELOADPRO			// 캐릭터 DB에서 읽어오기 : Neuz, Trans, login, World, Certifier, Account( ini : SKIP_TRACKING 추가 )
// 2005/05/23
#define		__J0519						// 캐릭터 명 변경	- 트랜스, 코어, 로그인, 월드, 클라
// 2005/05/24
#define		__XJUMP0530					// 점프력 DST_JUMPING적용 클라/월드
#define		__XEFFECT0530				// 번개이펙트 레벨별로 다르게 - 클라
#define		__S050524_SM_ITEM			// 상용화 아이템

#define		__J0524		// 길드명 변경, 팩아이템	- 코어, 월드, 클라

#define		__J0608						// 세트 효과 - 클라, 월드
#define		__YENCHANT_0608				// 인첸트 - 클라, 월드

#define		__XITEMBUFF					// 아이템버프 클라/월드/트랜스/코어 - 스킬인플루언스 초기화필요/DB저장필요
#define		__PIERCING_SM_TIME			// 아이템 기간제, 사용화, 피어싱( DB - Add ItemEtc, SendItem ) - 트랜스, 코어, 월드, 클라

#define __CURRENT_LANG 1 //LANG_ENG
#define __H1207_IPSET__ //Set IP in ini
#define __MODELRENDEROPTION //bRenderOption in mdl files


#ifdef __ACCOUNTSERVER
#define		__SERVER				// 클라이언트 전용코드를 빌드하지 않기 위한 define
#define		__SCHOOL0701			// 학교 이벤트
#define		__CHARGEDITEM0728		// 유료 아이템1
#define		__S1025_IP_CUT			// Account, Neuz
#define		_MULTI_LANGUAGE_		// IME작업

#if	  defined(__INTERNALSERVER)	// 내부 사무실 테스트서버 
	#define		__NOLOG					// 상품 아이템 로그 남기지 않게 하기
	#define		__S0114_RELOADPRO	// 캐릭터 DB에서 읽어오기 : Neuz, Trans, login, World, Certifier, Account( ini : SKIP_TRACKING 추가 )

#elif defined(__TESTSERVER)		// 외부 유저 테스트서버 
	#define		__NOLOG					// 상품 아이템 로그 남기지 않게 하기

#elif defined(__MAINSERVER)		// 외부 본섭
	#define		__SERVERBATTLE0828		// 서버별 대항전
#endif	// end - 서버종류별 define 
#endif

#ifdef __CACHESERVER
#define __SERVER				// 클라이언트 전용코드를 빌드하지 않기 위한 define
#define __XDUELPARTY0531
#define __TAG0525
#define	__NEWGUILD				// 길드 
#define	__ADDNEWGUILD			// 길드 기능 추가
#define	__GUILDWAR
#define	__CHARGEDITEM0728		// 유료 아이템1
#define	__SO1014				// 소켓 예외 처리( 캐쉬, 인증, 로그인 )
#define	__REPLACE1021			// 맵간 이동 버그 수정	// 캐시
#define	__OPTIMIZETHAI0805		// 객체 패킷 최적화
#define	__DISPLAY_PLAYER1115


#define	_MULTI_LANGUAGE_		// IME작업
#define	__BUGFIX_POS0519		// 좌표이상 
#define	__SOCKLIB0516			// 소켓 결함 수정	- 인증, 로그인, 캐시(2005/05/23)

#if	  defined(__INTERNALSERVER)	// 내부 사무실 테스트서버 

	#define		__GUILDVOTE				// 길드 투표 

	#define		__DOS1101
	#define		__KEEP_ALIVE1116
	#define		__INSTANCE_DUNGEON
	#define		__VERIFY_ARCHIVE1129
	#define		__BUGFIX_ROLLBACK1207

#elif defined(__TESTSERVER)		// 외부 유저 테스트서버 

	#define		__GUILDVOTE				// 길드 투표 

#elif defined(__MAINSERVER)		// 외부 본섭 

#endif	// end - 서버종류별 define 
#endif

#ifdef __CERTIFIER
#define		__SERVER			// 클라이언트 전용코드를 빌드하지 않기 위한 define
#define		__CRC
#define		__SCHOOL0701		// 학교 이벤트
#define		__SO1014			// 소켓 예외 처리( 캐쉬, 인증, 로그인 )
#define		__BOT1018
#define		__OPTIMIZETHAI0805		// 객체 패킷 최적화
#define		__CLEARDUM1105



#define		_MULTI_LANGUAGE_	// IME작업
#define		__SOCKLIB0516		// 소켓 결함 수정	- 인증, 로그인, 캐시

#if	  defined(__INTERNALSERVER)	// 내부 사무실 테스트서버 

	#define		__KEEP_ALIVE1116		// KEEP ALIVE
	#define		__S0114_RELOADPRO		// 캐릭터 DB에서 읽어오기 : Neuz, Trans, login, World, Certifier, Account( ini : SKIP_TRACKING 추가 )

#elif defined(__TESTSERVER)		// 외부 유저 테스트서버 


#elif defined(__MAINSERVER)		// 외부 본섭


#endif	// end - 서버종류별 define 
#endif

#ifdef __CORESERVER
#define	__SERVER								// 클라이언트 전용코드를 빌드하지 않기 위한 define
#define	__XDUELPARTY0531
#define	__XCLOAK614
#define	__TAG0525
#define	__S0528									// 메신저 MAX값
#define	__NEWGUILD								// 길드  
#define	__GUILDWAR
#define	__ADDNEWGUILD							// 길드 기능 추가
#define	__GUILD0712								// 길드 추가
#define	__SL0722								// 길드창고 로그 추가( 옵션, 카운트, 유니크 ), 길드 전투 로그
#define	__H0621_GUILDRANK__
#define	__CHARGEDITEM0728						// 유료 아이템1
#define	__BUGFIX_FAMEOVERFLOW1027				// 명성치 오버플로우 수정	// 클라/월드/데이터베이스/코어
#define	__XINFL1005								// 스킬인플루언스 타이머 단위 변경-뉴즈/월드/트랜스/코어
#define	__OPTIMIZETHAI0805						// 객체 패킷 최적화
#define	__SSVRBANK								// 서버셑 뱅크
#define	__S1012_SHOPCOST						// World, Neuz, Core
#define	__SSKILLINFLUENCE						// 스킬 인플런스 저장
#define	__SM_CODE_0729
#define	__S1008_BUG_MESSENGER					// world, core, Trans( input Nuez Recompile )( SQL_DB MESSENGER_STR, MESSENGER ADD -> m_dwState )
#define	__11_MONTH_JOB_PRO						// XOPT0617은 뺄것 Neuz, World, Core, Trans ( 2차전직 ), 스킬컨버트, 태스크바컨버트. SQL_DB CHARACTER_TBL : m_dwSkillPoint 추가, Base Value : 0, CHARACTER_STR S1, U1
#define	__YDIALOGBOX_COLOR0309					// 말풍선 색상 교체
#define __GUILDQUEST0826						// 길드퀘스트 클라/월드.
#define	__EXPEXPAND1104							// 경험치 변수 8BYTE 사용	// 클라/월드/데이터베이스/코어		
#define	__V041111_UPGRADECHAT
#define	__OPTIMIZEMOVERITEM1203					// 카드, 큐브 제거	// 월드/클라/데이터베이스/코어

#define	_MULTI_LANGUAGE_						// IME작업
#define	__NPP_050308							// 클라/월드/코어/디비 
#define	__ITEMNUM1025							// 아이템 개수 BYTE에서 short로 변경	// 클라/월드/데이터베이스/코어
#define __S1004_ADDITEM
// 05.06.07
#define	__V050322_CACHEQUEST
#define	__J0601									// 감청	// 트랜스, 코어, 월드, 클라
#define	__S0504_FLY								// 비행 룰 변경	Neuz/World/Trans/Core

#if	  defined(__INTERNALSERVER)	// 내부 사무실 테스트서버 

	#define		__GUILDVOTE					// 길드 투표 
	#define		__XFLYAI0524
	#define		__INSTANCE_DUNGEON
	#define		__S1201_NEW_SM_CODE			// Neuz, World, Trans, Core :: 새로운 유료화 아이템(PropItem 추가 : bCharged)

// 2005/05/23
	#define		__J0519						// 캐릭터 명 변경	- 트랜스, 코어, 로그인, 월드, 클라
	#define		__J0524						// 길드명 변경, 팩아이템	- 코어, 월드, 클라
	#define		__S050524_SM_ITEM			// 상용화 아이템
// 2005/06/09
	#define		__XITEMBUFF					// 아이템버프 클라/월드/트랜스/코어 - 스킬인플루언스 초기화필요/DB저장필요
	#define		__PIERCING_SM_TIME			// 아이템 기간제, 사용화, 피어싱( DB - Add ItemEtc, SendItem ) - 트랜스, 코어, 월드, 클라

#elif defined(__TESTSERVER)		// 외부 유저 테스트서버 

	#define		__NOTIFYSTART0706			// 런쳐에게 시작 알림 방식을 이벤트로  
	#define		__GUILDVOTE					// 길드 투표 

#elif defined(__MAINSERVER)		// 외부 본섭

#endif	// end - 서버종류별 define 
#endif
#ifdef __LOGINSERVER
#define __SERVER				// 클라이언트 전용코드를 빌드하지 않기 위한 define
#define	__SO1014				// 소켓 예외 처리( 캐쉬, 인증, 로그인 )
#define	__OPTIMIZETHAI0805		// 객체 패킷 최적화



#define	_MULTI_LANGUAGE_		// IME작업
#define	__SOCKLIB0516			// 소켓 결함 수정	- 인증, 로그인, 캐시

#if	  defined(__INTERNALSERVER)	// 내부 사무실 테스트서버 

	#define		__S1011_PING			// Login, Neuz
	#define		__REMOVE_MYMAP21209
	#define		__S0114_RELOADPRO	// 캐릭터 DB에서 읽어오기 : Neuz, Trans, login, World, Certifier, Account( ini : SKIP_TRACKING 추가 )

// 2005/05/23
	#define		__J0519		// 캐릭터 명 변경	- 트랜스, 코어, 로그인, 월드, 클라

#elif defined(__TESTSERVER)		// 외부 유저 테스트서버 

	#define		__S1011_PING			// Login, Neuz

#elif defined(__MAINSERVER)		// 외부 본섭


#endif	// end - 서버종류별 define 
#endif


#ifdef __CLIENT
#if !defined( _DEBUG ) && defined( __ONLINE )
//#define __FULLSCREEN
#endif

#ifdef __SINGLE 
	#undef __ONLINE
	#undef __0411
#endif

#define		__SMUTEX						// 게임 두개 실행이 안되게 하기
#define		__XDEBUG
#define     __VSFX040712
#define		__XTURBO
#define		__XGAU0520						// 새롭게 바뀐 HP,완드 게이지
#define		__XFXP0521						// 프로퍼티에 FXP추가.
#define		__XFAME0521						// 새로운 명성 시스템.
#define		__XDUELPARTY0531				// 극단듀얼.
//#define		__XKEYEDGE					// 핫키 누르고있으면 한번만 체크되게.
#define		__XCLOAK614
#define		__X0617_PROP					// 속성 컬럼 프로퍼티 추가.
#define		__RENDER_JOBLV0527				// 잡레벨표시 
#define     __Y0422							// PVP창
#define     __Y0601							// 옵션기능 커맨드명령어로 제어 가능
#define     __Y0602							// 게임 윈도우 스크롤바 휠로 움직임 가능
#define     __Y0603							// 명중률 수정 23->25로...
#define     __Y0603_SKILL_LVUP				// 스킬레벨업시 경험치 1포인쌓이는것을 프로퍼티 값 참조...
#define     __YDEULPARTY_NOEXP				// PVP시 경험치 감소 없음
#define     __Y0615					
//#define		__Y0615_KEYPUSH				// 단축키 연속 누름 방지
#define		__YMOON_1019					//달뜨고 지기, 해뜨고 지기 - 클라
#define		__YMOVE_MARK_EX					// 무브마크 회전 - 클라
#define     __YTREE_TOPDOWN_050103			// 스킬 트리 탑/다운 기능 - 클라
#define     __YCAMERA_EX					// 카메라 - 클라

#define		__S0602							// 최근 접속 플레이 서버 표시
#define		__S0602_1						// 상태 변화 스킬 과 스킬 사용 알림 설정
#define		__S0603							// 확인창 또 안나오게 하기
#define		__S0610							// 메신저 버그 (차단 / 삭제가 안나옴 )
#define		__S0701							// 길드 망토 수정
#define		__TAG0525						// 쪽지 기능 추가
#define		__BUGFIX_SHORTCUTCHAT			// 채팅숏컷 디비저장 
#define		__LPARTYLEVEL0603				// 파티레벨업 운영자기능추가 
#define     __BUYITEM_METHOD_CHANGED0603	// 아이템 갯수 표시 
#define		__RENDER_SERVERINFO0608			// 서버정보 표시 	


#define		__NEWGUILD						// 길드  
#define		__GUILDWAR
#define		__H0621_GUILDRANK__
#define		__H0809_GUILDRANK__
#define		__OPTIMIZETHAI0805				// 객체 패킷 최적화
#define		__UPGRADEBASE					//재련, 속성 무기, 방어구
#define		__GUILD_CONTRIBUTEITEM			// 길드지원변경 
#define		__XFLYAI0524					// 비행몬스터 AI중 패턴이동부분.
#define		__H0531_PROP_OPT				//재련, 속성 무기, 방어구
#define		__SCHOOL0701					// 학교 이벤트
#define		__ADDNEWGUILD					// 길드 기능 추가
#define		__NAN0713
#define		__GUILD0712						// 길드 추가
#define		__SSVRBANK						// 서버셑 뱅크
#define		__S1025_IP_CUT					// Account, Neuz
#define		__BUGFIX_FAMEOVERFLOW1027		// 명성치 오버플로우 수정	// 클라/월드/데이터베이스/코어
#define		__XACCFUEL0708					// 가속연료 저장.
#define		__YSBANK_IMAGE1014				// 서버뱅크 미사용부분 이미지뿌리기
#define		__X1022							// 플레이어위의 HP바 깜빡임 잘보이게. 클라
#define		__X1012							// DST_STAT_ALLUP - 클라/월드/트랜스
#define     __LOGIN_DISCONNECT				// 접속불가시 타임아웃
#define		__YGUIDESYSTEM0923				// 자동 도움말
#define		__YNEWPERSONSHOP0910			// 개인상점 업데이트
#define		__XALTTAB						// 창모드/알트탭 지원
#define		__XINFL1011						// 스킬 인플런스 타플레이어도 시리얼라이즈. 클라/월드/트랜스.
#define		__XINFL1005						// 스킬인플루언스 타이머 단위 변경-뉴즈/월드/트랜스/코어
#define		__NQUESTITEM_INFO_040917		//	퀘스트 아이템 정보창;lenajang
#define		__N_ITEMEXPLAIN_040916			//	아이템 추가 설명;lenajang
#define		__XPVP0611						// 신 명성치 적용
#define		__XITEMDROP0908					// 아이템 떨구는 효과 - 클라
#define		__X0907							// 빗자루 바운딩 수정/ 빗자루o3d도 같이 올려야함.
#define		__X0906							// 충돌처리 조금 수정. / 접속끊을때 가속 플랙 해제
#define		__X0823							// 버프스킬 저장후 SetDestParam 재 세팅.
#define		__YATTR_TIP
#define		__S1012_SHOPCOST				// World, Neuz, Core
#define		__S1004_ADDITEM					// World, Neuz, Trans
#define		__S1001_QUESTCANCEL				// World, Neuz
#define		__S0920_CHATTING				// World, Neuz
#define		__S0420							// ITEM EVENT Neuz, World
#define		__SSKILLINFLUENCE				// 스킬 인플런스 저장
#define		__SSKILLBUFF_0825				// 스킬 버프 클라
#define		__SMEBUG_0831					// Messenger Bug
#define		__SM_CODE_0729					// 유료 아이템 구조
#define		__S0810_NOTMONNAME				// 몬스터 이름 On / Off ( ~키 이용 )
#define		__S0809_GM_SCROLL				// 길드멤버 창에 스크롤바 생성
#define		__S0806_KEY_CHAR				// 키보드로 캐릭터 선택가능하게 하기
#define		__XGLARE
#define		__YCOMM_TASK_MENU				// 상용화 아이템 테스크메뉴 등록
#define     __YATTRICON						// 몬스터 속성 아이콘표시
#define		__CHARGEDITEM0728				// 유료 아이템1
#define     __YIMPOWER_WEAPON				// 임파워 무기 스킬
#define		__YICE_MISSILE					// 매지션 아이스 미사일 스킬
#define		__YADD_SKILL					// 추가스킬 작업
#define		__XSKILL0806					// 추가스킬 작업
#define		__XSTUN0803						// 스턴상태 추가.
#define		__XTEXTURE_EX					// 확장 텍스쳐.
#define		__XBUG0813						// 지속스킬이펙트. 버그 수정
#define		__X0811							// 자원몹 쪼그라들기.
#define		__X0721							// 무버 이펙트(라이젬)
#define		__XRANGECLEAR					// 몹이쏜 원거리 sfx의 hit id클리어.
#define		__NEWPICK						// 정밀 피킹. 박스피킹 먼저 -> 정밀피킹.
#define		__XCOLLECT0705					// 채집 - 04.07.05
#define		__XRANGE0713					// 공격시 거리 계산 법 바뀜.
#define		__X0715							// DST_RESIST_ALL로 바뀜.
#define		__SCHOOL0719					// 학교 대항전 이벤트 추가
#define		__REFACTORING_DAMAGE040923		// 데미지처리 코드정리 
#define		_MULTI_LANGUAGE_				// IME작업

// vampyre begin
#define		__AIMOVER
#define		__NEWQUEST
#define		__MESSENGER // 제거 완료 
#define		__VCONSTANT
#define		__VMULTIIME // 제거 완료 
#define     __VMULTILANG
#define		__VAISETCALLHELPER
#define		__V040901  // 제거 완료 
#define		__VCONSTANT						// 난이도 수치 설정
#define		__VIMEMODIFY //  제거 완료 
#define		__VNEWDIALOG //  제거 완료 
#define		__VDAYRESPAWN //  제거 완료 
#define		__VSND
// vampyre end 

#define		__BUGFIX_SELECTSERVER1102
#define		__YCHAR_SETTING
#define		__NEWATTACK0922					// 새로운 공격계산 //클라/월드  // (스탯도 초기화해야함)
#define		__NEWATTACK0922_VER2			// 발란스 추가분 월드/클라 
#define		__BUGFIX_CALCLINKLV041220		// 링크레벨 계산오류 수정 클라/월드 



#define		__ITEMCOOLTIME_VER2_050308	// 아이템 쿨타임2차버젼 클라/월드
#define		__OPT_REGIONATTR041230		// 영역검사 방법수정 Neuz, World
#define		__NPP_050308				// 클라/월드/코어/디비 
#define		__ACROBAT_0504				// 클라/월드/beast/Trans
#define		__YCOOLTIME_0214			// 쿨타임 - 클라
#define		__ITEMNUM1025				// 아이템 개수 BYTE에서 short로 변경	// 클라/월드/데이터베이스/코어

#define		__V050524_QUEST				// 캐쉬 퀘스트 개선 
#define		__V050523_BUGFIX_CHATFILTER
#define		__V050408_CHATBUGFIX		// 포커스 이동후 채팅입력창에 재포커스할 때 작성하던 내용 사라지는 버그 수정 
#define		__V050322_QUESTTITLE		// 대화시 퀘스트 대화에는 퀘스트명이 상단에 파란 글시로 출력된다.
#define		__V050322_CHATLOCK			// 채팅에 Lock기능 추가 
#define		__V050322_CACHEQUEST
#define		__V050324_AISCAN
#define		__VCHATFILTER_20050316		// 각 채널별로 필터 저장하게 하기.
#define		__VBUGFIX_20050201			// 모든 채팅 필터에 일반채팅 디폴트 설정, 시작 매뉴에서 매뉴가 뒤로 깔리는 버그 수정, 채팅 스크롤 개선(지나간 글 읽기 쉽게 수정), 대만 IME 버그 수정 
#define		__VBUGFIX_20050105
#define		__SCRIPTFUNC0917
#define		__V041130_SKYLINE			// 제거 완료
#define		__V041128_UPGRADECREATEITEM // 아이템 생성 조건 강화. // 제거 완료
#define		__V041125_THAIFONTBUGFIX	// 태국 폰트 출력 버그 수정 // 제거 완료
#define		__V041123_ADDPROPLANG		// 프로퍼티에 랭귀지 추가 // 제거 완료
#define		__V041111_UPGRADECHAT		// 채팅 강화 // 제거 완료
#define		__V041215_UPGRADECHAT2		// 제거 완료
#define		__V041122_MUSIC				// define명 수정해서 불가피하게 변경함 // 덜 제거했음.
#define		__V041111_WNDORDER			// 제거 완료
#define		__VTITLECAPTION				// 제거 완료
#define		__VDIALOGMSGTEXTURE			// 제거 완료 
#define		__VNEWQUESTDLG				// 제거 완료 
#define		__VOPTEQUIP					// 제거 완료
#define     __VSCRIPTERRORCHECK			// 제거 완료
#define		__XBOSS1					// 클락웍스 보스. 0726도 같이 넣을것.
#define		__X0726						// m_objidHit -> m_idTarget
#define		__S1020_CHANGEFACE			// Neuz, World, SQL_DB Convert( Face Change( Convert : m_dwMode 초기화 값 536870912 + 1073741824 = 1610612736 ) )
#define		__11_MONTH_JOB_PRO			// XOPT0617은 뺄것 Neuz, World, Core, Trans ( 2차전직 ), 스킬컨버트, 태스크바컨버트. SQL_DB CHARACTER_TBL : m_dwSkillPoint 추가, Base Value : 0, CHARACTER_STR S1, U1
#define		__S1109_GETJOB_COMMAND		// GM명령 : Job이름 가지고 오기 // Neuz
#define		__YNEWPERSONSHOP_EX1026		// 개인상점 아이템 올릴때 이미지 뿌리기 - 클라
#define		__YSTATIC_MONEY1028			// 돈표시 자릿수 구분하기
#define		__YITEMTOOLTIP_COLOR		// 레어, 유니크 아이템 툴팁 네임 색깔 변경 - 클라
#define		__YDECIMAL1223              // 자리수 구분 - 클라
#define		__YDUNGEON_TRIGGER          // 던전 트리거 작업 - 클라, 월드
#define		__YWATER_ANI_EX				// 물에니 갯수 확장 - 클라
#define		__N_WATERFRAME_050202		// 물 관련 시스템 변화
#define		__YMONSTER_BUFFRENDER		// 몬스터 버프 표시하기 - 클라
#define		__DUNGEON_1118				// 던전 공용디파인, 컨트롤 오브젝트 클라/월드
#define		__YEMOTICON_0223			// 이모티콘 기능 추가 - 클라
#define		__YDIALOGBOX_COLOR0309      // 길드, 파티, 외치기 말풍선 추가 - 클라/월드/코어
#define		__YTREEDAY_EVENT            // 식목일 이벤트 이펙트 - 클라
#define		__YDAMAGE_RENDER			// 데미지 정보 표시(옵션선택시) - 클라
#define		__XITEM0914					// 추가 아이템 능력
#define     __GUILDQUEST0826			// 길드퀘스트 클라/월드.
#define		__X1014_PROP				// 클라/월드/트랜스.
#define		__XAI1013					// 새로운 인공지능 - 클라/월드
#define		__EXPEXPAND1104				// 경험치 변수 8BYTE 사용	// 클라/월드/데이터베이스/코어
#define		__BUGFIX_MELEEATTACK1108	// 비행 몹 잡을 때 노 데미지 수정	// 클라/월드
#define		__S1108_BACK_END_SYSTEM		// Trans, World, Neuz : 백앤드시스템 
#define		__X1109						// 비번틀렸을때 엔터치면 자동으로 비번입력창으로 가기 - 클라
#define		__BUGFIX_DIALOGMSG1112
#define		__X1203						// IK3_THSWD -> IK3_SWD로 통합 클라/월드 11월버전 이후사용
#define		__XSKILL1206				// 2차전직 2단계스킬들 클라/월드/트랜스 프로퍼티 바뀜
#define		__XLADOLF					// 라돌프 클라
#define		__X1207						// 데미지가 0나오면 미스로 표시하던걸 0으로 표시. 클라
#define		__OPTIMIZEMOVERITEM1203		// 카드, 큐브 제거	// 월드/클라/데이터베이스/코어
#define		__XNEWCOLL0112				// 충돌 검사 업데이트 클라/월드
#define		__N_NAVIMARKING_050105		//	네비게이터에 위치 찍기. 클라/월드
#define		__N_OPTIONUNITY_041209		// 옵션창 탭으로 통합
#define		__XSKILL1216				// 2차전직 3단계 스킬 클라/월드
#define		__XDUALEQUIP				// 쌍칼때문에 이큅 처리방식 바뀜 - 클라/월드
#define		__S0113_CLOSECHATTINGROOM	// Neuz, World
#define		__XBUGFIX0117				// 던전들어갈때 버프상태 처리 클라/월드
#define		__X0118						// 쿨타임있는 스킬은 액션슬롯에 안들어가게 클라
#define		__XTEXTURE_EX2				// 확장텍스쳐 8개까지 쓸수있게.
#define		__X0128						// 쿨타임 버그 수정. 클라
#define		__X0201						// 프레임 0.0에 타점있을때 버그 수정 - 클라
#define		__S0126_MOTION_AUTORUN		// 모션 추가 오토 런( W키 연속 두번 => 오토런, 오토런상황에 W, D키를 누르면 풀림 )
#define		__S0414_INITSTAT			// World, Neuz 각각 스테이트 초기화 스크립트 추가
#define		__X0224						// 액션포인트 버그 수정.
#define		__N_TRIGGER_AREASET_050203	// Nuez/World/Trans/Beast
#define		__S_DONGEON_0504			// Neuz/World/Trans/Beast
#define		__BUGFIX_DUEL050407
#define		__S0504_FLY					// 비행 룰 변경	Neuz/World/Trans/Core
#define		__XSKILL0425				// 아크로뱃 관련 스킬 - 클라, 월드
#define		__S050504_QUESTITEM			// 퀘스트 아이템 수정 Neuz/World
#define		__YVISIBLE_BUFF_TIME		// 지속효과시간 표시 - 클라
#define		__YHAIR_HIDE				// 머리카락 없애기(특정 헬멧에 한하여.프로퍼티) - 클라
#define		__YSTAT_COLOR				// 스탯 표시 색상 변경( 원값보다 높거나 낮은경우 색상으로 표시 ) - 클라
#define		__YTAIL_EFFECT_EX			// 꼬리이펙트 모델적용 - 클라
#define		__YMOTIONHITCOUNT			// 모션히트포인트 카운터 - 클라, 월드
#define		__EXPDROPLUCK0524			//  prj.m_adwExpDropLuck 100->120		- 클라, 월드
#define		__18 
#define		__PVP
// 05.06.07
#define		__YESCAPE_MOTION			// 탈출모션 - 귀환석 - 클라, 서버
#define		__J0601						// 감청	// 트랜스, 코어, 월드, 클라


#include "MsgVer.gen.h"

#if	  defined(__INTERNALSERVER)	// 내부 사무실 테스트서버 

	#define		MSG_VER		MASQ_MSG_VER		// 로그인 서버는 패킷 버전을 확인한다.

//	#define		__V050524_QUESTEMOTICON		// 캐쉬 퀘스트 개선 
	#define     __V050527_BUGFIX_CHATLOCK
	#define     __VFILEOPEN_20050215
	#define		__GUILDVOTE					// 길드 투표 
	#define		__S1011_PING				// Login, Neuz
	#define		__S1005_PARTY_MAP			// World, Neuz
	// ata2k
	#define		__YNOTICE_UNI1026			//공지사항 유니코드 지원
	#define		__YGUIDE_BUG_FIX			// 가이드 버그픽스 - 클라
//	#define		__YDEBUG
	#define		__YWALK_SOUND				// 발자국소리 히트포인트로 빼기 - 클라
	#define		__YSMOOTH_OBJ				// 부드럽게 생성 - 클라
	#define		__X1006						// 서버선택화면에서 "Full"메시지 다국어화
	#define		__XEFFECT1006				// 아이템 이펙트 바뀜. 물,바람,땅 속성 이펙트추가. - 클라/월드
	#define		__KEEP_ALIVE1116
	#define		__INSTANCE_DUNGEON
	#define		__SHOPINVENTORY1201			// 클라/월드
	#define		__S1201_NEW_SM_CODE			// Neuz, World, Trans, Core
	#define		__S0114_RELOADPRO			// 캐릭터 DB에서 읽어오기 : Neuz, Trans, login, World, Certifier, Account( ini : SKIP_TRACKING 추가 )
// 2005/05/23
	#define		__J0519						// 캐릭터 명 변경	- 트랜스, 코어, 로그인, 월드, 클라
// 2005/05/24
	#define		__XJUMP0530					// 점프력 DST_JUMPING적용 클라/월드
	#define		__XEFFECT0530				// 번개이펙트 레벨별로 다르게 - 클라
	#define		__S050524_SM_ITEM			// 상용화 아이템

	#define		__J0524		// 길드명 변경, 팩아이템	- 코어, 월드, 클라

	#define		__J0608						// 세트 효과 - 클라, 월드
	#define		__YENCHANT_0608				// 인첸트 - 클라, 월드

	#define		__XITEMBUFF					// 아이템버프 클라/월드/트랜스/코어 - 스킬인플루언스 초기화필요/DB저장필요
	#define		__PIERCING_SM_TIME			// 아이템 기간제, 사용화, 피어싱( DB - Add ItemEtc, SendItem ) - 트랜스, 코어, 월드, 클라
	
#elif defined(__TESTSERVER)  // 외부 유저 테스트서버 
	
	#define		MSG_VER		MASQ_MSG_VER		// 로그인 서버는 패킷 버전을 확인한다.

#ifndef _DEBUG
	//#define	__USE_NPROTECT
	//#define	__NPROTECT_VER	3
#endif	// _DEBUG

	#define		__DUMP0920
	#define     __GUILDVOTE					// 길드 투표
	#define		__S1011_PING				// Login, Neuz
	#define		__XEFFECT1006				// 아이템 이펙트 바뀜. 물,바람,땅 속성 이펙트추가. - 클라/월드
	#define		__YPERSENTTOPOINT           // 스킬퍼센트율에서 스킬포인트로 전화 - 클라
//	#define		__YWALK_SOUND				// 발자국소리 히트포인트로 빼기 - 클라
	#define		__SHOPINVENTORY1201			// 클라/월드

#elif defined(__MAINSERVER)  // 외부 본섭

	#define		MSG_VER		MASQ_MSG_VER		// 로그인 서버는 패킷 버전을 확인한다.

	#ifndef _DEBUG
		//#define	__USE_NPROTECT
		//#define	__NPROTECT_VER	3
	#endif	// _DEBUG

	#define		__SERVERBATTLE0828
	#define		__DUMP0920
	#define		__YPERSENTTOPOINT           // 스킬퍼센트율에서 스킬포인트로 전화 - 클라

#endif	// end - 서버종류별 define 

#endif 

#ifdef __WORLDSERVER

#define __SERVER
// lux
#define __XDEBUG
#define __X15
#define __XDUELPARTY				// 사용안함
#define __XNEWSTEAL
#define __XTURBO
#define __XFXP0521
#define	__XDUELPARTY0531			// 극단듀얼. 클라/월드/트랜스/캐쉬/코어
#define __XBUFF0527					// 버프스킬 클라에 전송
#define __XCLOAK614
#define __X0617_PROP				// 속성 프로퍼티 추가 
#define	__TAG0525					// 쪽지 기능 추가
#define __BUGFIX_SHORTCUTCHAT		// 채팅숏컷 디비저장 (20040530)
#define __LPARTYLEVEL0603			// 파티레벨업 운영자기능추가

#define __Y0329
#define __Y0402_PROP
#define __Y0413
#define __Y0414
#define __Y0414_PROP
#define __Y0414_MPOWER
#define __Y0420_PROP
#define __Y0420_PROP_EXP
#define __Y0420_EXP
#define __Y0423
#define	__Y0513
#define __Y0603						// 명중률 수정 23->25로...
#define __Y0603_SKILL_LVUP			// 스킬레벨업시 경험치 1포인쌓이는것을 프로퍼티 값 참조...
#define __YDEULPARTY_NOEXP			// PVP시 경험치 감소 없음
#define __Y0615						// 
#define	__S0603						// 확인창 또 안나오게 하기
#define	__S0528						// 메신저 MAX값
#define	__S0603_PATRTY_SKILL		// 극단스킬 거리제한
#define	__S0604						// 아이템 생성등 영문으로 생성을 할수 있게 하기
//#define	__S0608					// 로그에서 모든것을 영문으로 하기( "땅", "퀘스트" )
#define __S0701						// 길드 망토 수정
#define	__DEBUG0615
#define	__SEAM
#define	__BUGFIX_INFINITELOOP041020
#define __VERIFYLINKMAP1017
#define	__VERIFY_LOOP041010

#define	__POSTAIMSG1008				// jeff 데드락
#define	__BUGFIX_FAMEOVERFLOW1027	// 명성치 오버플로우 수정	// 클라/월드/데이터베이스/코어
#define	__X1012						// DST_STAT_ALLUP - 클라/월드/트랜스
#define	__YNEWPERSONSHOP0910		// 개인상점 확장
#define	__XNORUNAWAY				// 몹이 도망가지 않게 막음. - 월드
#define	__X0902						// 몬스터가 추적하다 10초지나면 포기.
#define	__XINFL1011					// 스킬 인플런스 타플레이어도 시리얼라이즈. 클라/월드/트랜스.
#define	__XINFL1005					// 스킬인플루언스 타이머 단위 변경-뉴즈/월드/트랜스/코어
#define	__OPTIMIZETHAI0805			// 객체 패킷 최적화
#define	__DEADLOCK__
#define	__SKILLSTATE0915
#define	__REFACTORING_DAMAGE040923	// 데미지처리 코드정리 

#define	__NEWGUILD					// 길드 
#define	__GUILD_CONTRIBUTEITEM
#define	__XACCFUEL0708				// 가속연료 저장.
#define	__SCHOOL0701				// 학교 이벤트
#define	__GUILDWAR
#define	__ADDNEWGUILD				// 길드 기능 추가
#define	__GUILD0712					// 길드 추가
#define	__SCHOOL0719				// 학교 대항전 이벤트 추가
#define	__XRANGE0713				// 공격시 거리 계산 법 바뀜.
#define	__NAN0713
#define	__SL0722					// 길드창고 로그 추가( 옵션, 카운트, 유니크 ), 길드 전투 로그
#define	__XCOLLECT0705				// 채집 
#define	__XRANGECLEAR				// 몬스터 원거리 공격 버그 수정.
#define	__H0531_PROP_OPT			//재련, 속성 무기, 방어구
#define	__UPGRADEBASE				//재련, 속성 무기, 방어구
#define	__H0621_GUILDRANK__
#define	__H0809_GUILDRANK__
#define __UPGRADEBASE_EX			// 제련 인터페이스 업그레이드
#define	__X0811						// 자원몹 쪼그라들기.
#define	__S0813_LINKATTACK			// 링크어택
#define	__SSVRBANK					// 서버셑 뱅크
#define	__SM_SHOUT_0728				// 유료 아이템 외치기 전체
#define	__SM_ITEM100_0728			// 유료 아이템 회복 100 %
#define	__SM_PARTYSKILL_0728		// 유료 아이템 파티스킬 ( 참조 : #define	__S0603_PATRTY_SKILL		// 극단스킬 거리제한 )
#define	__SM_STATE_0729				// 유료 아이템 ReState 스탯 재분배
#define	__SM_MPFP100_0729			// 유료 아이템 100% 지속 ( MP, FP )
#define	__SM_CODE_0729				// 유료 아이템 구조
#define	__SSKILLINFLUENCE			// 스킬 인플런스 저장
#define	__S0909_UPGRADEITEM_LOG		// World (제련로그 남기기)
#define	__S0910_NEWITEM_LOG			// Trans, World
#define	__S0420						// ITEM EVENT Neuz, World
#define	__S0920_CHATTING			// World, Neuz
#define	__S1001_QUESTCANCEL			// World, Neuz
#define	__S1004_ADDITEM				// World, Neuz, Trans
#define	__S1008_BUG_MESSENGER		// World, Core, Trans( input Nuez Recompile )( SQL_DB MESSENGER_STR, MESSENGER ADD -> m_dwState )
#define	__S1012_SHOPCOST			// World, Neuz, Core
#define	__YADD_SKILL				// 추가스킬 작업
#define	__YICE_MISSILE				// 매지션 아이스 미사일 스킬
#define __YIMPOWER_WEAPON			// 임파워 무기 스킬
#define	__XTEXTURE_EX				// 확장 텍스쳐.
#define	__XSTUN0803					// 스턴상태 추가.
#define	__XSKILL0806				// 추가스킬 작업
#define	__CHARGEDITEM0728			// 유료 아이템1
#define	__XFLYAI0524				// 비행몬스터 이동인공지능
#define	__YATTR_TIP
#define	__X0823						// 버프스킬 저장후 SetDestParam 재 세팅.
#define	__X0906						// 충돌처리 조금 수정 / 비행중 접속끊으면 멈춤.
#define	__X0907_CORR				// 최초 공격시 몹 좌표 보정.
#define	__XPVP0611					// 신 명성치 포인트 적용.
#define	__X0909						// 전투중 거래/친구추가 금지 
#define	__XITEMDROP0908S			// 아이템 떨구는 효과 - 서버

// vampyre begin
#define __PARTS
#define	__NEWQUEST
#define	__SMC_COMPILER
#define	__VDAYRESPAWN
#define	__V040901
#define	__VAISETCALLHELPER
#define	__VCONSTANT
#define	__VSND
#define __VOPTEQUIP
#define __VSCRIPTERRORCHECK
#define	__VDIALOGMSGTEXTURE	
#define __VTITLECAPTION
// vampyre end

#define	__VERIFY_MEMPOOL
//#define	__ALL_PROCESS_SERIALIZE041005
//#define	__SINGLE_PROCESS_THREAD

#define	__BUGFIX_MELEEATTACK1108
#define __YCHAR_SETTING
#define	__NEWATTACK0922						// 새로운 공격계산 //클라/월드  // (스탯도 초기화해야함)
#define	__NEWATTACK0922_VER2		// 발란스 추가분 월드/클라 
#define __NEWDROPITEM


#define	__ITEMNUM1025				// 아이템 개수 BYTE에서 short로 변경	// 클라/월드/데이터베이스/코어
#define	__ITEMCOOLTIME_050225		// 아이템 쿨타임적용 월드만 
#define	__ITEMCOOLTIME_VER2_050308	// 쿨타임 시스템 확장 (뉴즈, 월드)
#define	__NPP_050308				// 클라/월드/코어/디비 
#define	__ACROBAT_0504				// 클라/월드/beast/Trans
#define	__BUGFIX_ABRADE0128
#define	__OPT_REGIONATTR041230		// CPU점유율 감소 클라, 월드 

#define		_MULTI_LANGUAGE_			// IME작업
#define		__XUNEQ1006					// 장착되어선 안되는 장비가 장착되어 있을때 접속하면 벗김.-월드
#define		__XAI1013					// 새로운 인공지능 - 클라/월드
#define		__X1014_PROP				// 클라/월드/트랜스.
#define		__S1020_CHANGEFACE			// Neuz, World, SQL_DB Convert( Face Change( Convert : m_dwMode 초기화 값 536870912 + 1073741824 = 1610612736 ) )
#define		__EXPEXPAND1104				// 경험치 변수 8BYTE 사용	// 클라/월드/데이터베이스/코어
#define		__11_MONTH_JOB_PRO			// XOPT0617은 뺄것 Neuz, World, Core, Trans ( 2차전직 ), 스킬컨버트, 태스크바컨버트. SQL_DB CHARACTER_TBL : m_dwSkillPoint 추가, Base Value : 0, CHARACTER_STR S1, U1
#define		__S1108_MONSTER_CREATE		// 스크립트 몬스터 생성 MONSTER_CREATE	// World, Neuz
#define     __GUILDQUEST0826			// 길드퀘스트 클라/월드
#define		__XBOSS1					// 클락웍스 보스.
#define		__X0726						// m_objidHit -> m_idTarget
#define		__V041111_UPGRADECHAT		// 채팅 강화
#define		__V041123_ADDPROPLANG		// 프로퍼티에 랭귀지 추가 
#define		__XITEM0914					// 추가 아이템 능력
#define		__DUNGEON_1118				// 던전 공용디파인, 컨트롤 오브젝트 클라/월드
#define		__X1203						// IK3_THSWD -> IK3_SWD로 통합함. 클라/월드
#define		__XSKILL1206				// 2차전직의 2단계 레벨 스킬들. 클라/월드/트렌스
#define		__XSKILL1216				// 2차전직의 3단계 레벨 스킬들. 클라/월드
#define		__S1215_PARTYEXP			// 파티경험치 수식 검사
#define		__BUGFIX_ROLLBACK1207		// 아이템 복사	// 월드/캐시
#define		__EVE_FLY0621				// 1회용 썰매	// 월드
#define		__OPTIMIZEMOVERITEM1203		// 카드, 큐브 제거	// 월드/클라/데이터베이스/코어
#define		__S1108_BACK_END_SYSTEM		// 백앤드시스템 Trans, World, Neuz
#define		__V050322_CACHEQUEST
#define		__V050524_QUEST				// 캐쉬 퀘스트 개선 
#define		__V050426_REMOVERESPAWN		// 리스폰 삭제 개선 
#define		__V050324_AISCAN			// AI 개선 
#define     __SCRIPTFUNC0917
#define		__VMULTILANG
#define		__VSFX040712				// 이펙트 개선
#define		__BUGFIX_CALCLINKLV041220	// 링크레벨 계산오류 수정 클라/월드 
#define		__VIRTOB1221				// 가상 오브젝트. 월드
#define		__YDUNGEON_TRIGGER          // 던전 트리거 작업 - 클라, 월드
#define		__XDUALEQUIP				// 쌍칼땜에 이큅 패킷 바뀜. 클라/월드
#define		__YDIALOGBOX_COLOR0309      // 길드, 파티, 외치기 말풍선 추가 - 클라/월드
#define		__N_NAVIMARKING_050105		//	네비게이터에 위치 찍기. 클라/월드
//#define		__S0105_ACCOUNT_CACHE		// Character Cache -> Account Cache Change	Trans, World
#define		__XNEWCOLL0112				// 좀더 정확한 충돌처리, 문뚫고가기 - 클라/월드
#define		__S0113_CLOSECHATTINGROOM	// Neuz, World
#define		__XBUGFIX0117				// 던전 들어갈때 버프상태 처리  클라/월드.
#define		__XMENTAL0119				// 멘탈스트라이크가 정신공격에서 마법공격으로 바뀜, 프로퍼티도 바꿀것EXT_MAGICATK로. - 월드.
#define		__GIFTBOX0127
#define		__DROPEVENT0201
#define		__X0128						// 쿨타임관련버그 수정 클라/월드
#define		__S0414_INITSTAT			// World, Neuz 각각 스테이트 초기화 스크립트 추가
#define		__X0224						// 액션포인트 버그  수정 클라/월드
#define		__XSKILL0302				// 앗살라알라이쿰이 FP를 이용하던것을 MP로 이용하게 바꿈
#define		__N_TRIGGER_AREASET_050203	// Nuez/World/Trans/Beast
#define		__BUGFIX_ABRADE0309			// 내구력 감소	IK2_ARMOR/IK2_ARMORETC	버그 수정 // 월드
#define		__BUGFIX_GUILDQUEST0310		// MonHuntStart 시 길드 마스터 주변 길드원만 클락워크로 이동시킨다.	// 월드
#define		__RANDOMRESPAWN0315
#define		__DROPEVENT0318				// __DROPEVENT0201의 확장 // 월드
#define		__GIFTBOX050323				// 선물 상자 열기 스크립트 처리	// 월드
#define		__S_DONGEON_0504			// Neuz/World/Trans/Beast
#define		__BUGFIX_DUEL050407			// 듀얼 조건 검사 추가	(뉴즈, 월드)
#define		__BUGFIX_REVIVAL0407
#define		__S0504_FLY					// 비행 룰 변경	Neuz/World/Trans/Core
#define		__XSKILL0425				// 아크로뱃 관련스킬 - 클라, 월드
#define		__S050504_QUESTITEM			// 퀘스트 아이템 수정 Neuz/World
#define		__YMOTIONHITCOUNT			// 모션히트포인트 카운터 - 클라, 월드
#define		__EXPDROPLUCK0524			//  prj.m_adwExpDropLuck 100->120		- 클라, 월드
#define		__18 
#define		__PVP
// 05.06.07
#define		__YESCAPE_MOTION			// 탈출모션 - 귀환석 - 클라, 서버
#define		__J0601						// 감청	// 트랜스, 코어, 월드, 클라

#if	  defined(__INTERNALSERVER)	// 내부 사무실 테스트서버 

//	#define		__XOPT0617					// 아이템옵션관련 시리얼라이즈 바뀐것.
	#define		__GUILDVOTE					// 길드 투표 
	#define		__SE0722					// 이벤트 , 채팅, 투명 풀기
	#define		__S1005_PARTY_MAP			// world, neuz
	#define		__XEFFECT1006				// 아이템 이펙트 바뀜. 물,바람,땅 속성 이펙트추가. - 클라/월드/트랜스
//	#define		__ENABLE_AMX041116			// 공격계산스크립트버젼(__NEWATTACK0922에 종속) 월드만   
	#define		__INSTANCE_DUNGEON
	#define		__LATENCYTWN1125			// 대만 지연 제거
	#define		__SHOPINVENTORY1201			// 클라/월드
//	#define		__XLADOLF					// 라돌프
	#define		__S1201_NEW_SM_CODE			// Neuz, World, Trans, Core :: 새로운 유료화 아이템
	#define		__S0114_RELOADPRO			// 캐릭터 DB에서 읽어오기 : Neuz, Trans, login, World, Certifier, Account( ini : SKIP_TRACKING 추가 )
	#define		__XPXP0303					// PXP깎은 시점을 바꿈. 월드.
	#define		__OPT_LINKMAP041220			// CPU점유율 감소 월드 
// 2005/05/23
	#define		__J0519						// 캐릭터 명 변경	- 트랜스, 코어, 로그인, 월드, 클라
// 2005/05/24
	#define		__XITEMBUFF					// 아이템버프 클라/월드/트랜스/코어 - 스킬인플루언스 초기화필요/DB저장필요

	#define		__XJUMP0530					// 점프력 DST_JUMPING 적용 클라/월드
	#define		__S050524_SM_ITEM			// 상용화 아이템
	#define		__J0524		// 길드명 변경, 팩아이템	- 코어, 월드, 클라

	#define		__J0608					// 세트 효과 - 클라, 월드
	#define		__YENCHANT_0608			// 인첸트 - 클라, 월드
	#define		__PIERCING_SM_TIME		// 아이템 기간제, 사용화, 피어싱( DB - Add ItemEtc, SendItem ) - 트랜스, 코어, 월드, 클라


#elif defined(__TESTSERVER)		// 외부 유저 테스트서버 

//	#define		__XOPT0617					// 아이템옵션관련 시리얼라이즈 바뀐것.
	#define		__GUILDVOTE					// 길드 투표 
	#define		__XEFFECT1006				// 아이템 이펙트 바뀜. 물,바람,땅 속성 이펙트추가. - 클라/월드
	#define		__SHOPINVENTORY1201			// 클라/월드
//	#define		__XLADOLF			 		// 라돌프
//	#define		__XPXP0303					// PXP깎은 시점을 바꿈. 월드.
	#define		__OPT_LINKMAP041220			// CPU점유율 감소 월드 

#elif defined(__MAINSERVER)		// 외부 본섭
 
//	#define		__XOPT0617					// 아이템옵션관련 시리얼라이즈 바뀐것. - 11_MONTH 버전 부터 이건 다시 빠짐.
	#define		__SERVERBATTLE0828

#endif	// end - 서버종류별 define 

#endif

#ifdef __DBSERVER
#define __SERVER					// 클라이언트 전용코드를 빌드하지 않기 위한 define
#define __XDUELPARTY0531
#define __XCLOAK614
#define __X0617_PROP
#define __XDEBUG
#define __TAG0525					// 쪽지기능 
#define __BUGFIX_SHORTCUTCHAT		// 채팅숏컷 디비저장 
#define __Y0603_SKILL_LVUP			// 스킬레벨업시 경험치 1포인쌓이는것을 프로퍼티 값 참조...
#define	__S0604						// 아이템 생성등 영문으로 생성을 할수 있게 하기
#define __S0701						// 길드 망토 수정
#define	__ENABLE_CONNECTIONPOOL0828
#define	__NEWGUILD					// 길드 
#define	__GUILDWAR
#define	__H0621_GUILDRANK__
#define	__H0809_GUILDRANK__
#define	__GUILD0712					// 길드 수정
#define	__ADDNEWGUILD				// 길드 기능 추가
#define	__SCHOOL0719				// 학교 대항전 이벤트 추가
#define	__SCHOOL0701				// 학교 이벤트
#define	__UPGRADEBASE				// 제련
#define	__OPTIMIZETHAI0805			// 객체 패킷 최적화
#define	__CHARGEDITEM0728			// 유료 아이템1
#define	__SSVRBANK					// 서버셑 뱅크
#define	__XFLYAI0524
#define	__BUGFIX_FAMEOVERFLOW1027	// 명성치 오버플로우 수정	// 클라/월드/데이터베이스/코어
#define	__S0709						// 컨버트 필요없는 버전으로 읽어오기, str형식의 ITEM, SKILL, QUEST 등등
#define	__SL0722					// 길드창고 로그 추가( 옵션, 카운트, 유니크 ), 길드 전투 로그
#define	__X1012						// DST_STAT_ALLUP - 클라/월드/트랜스
#define	__RESIST_S0910				// 속성 아이템 지급 // DB 프로시저와 컬럼이 추가 되어야 함( CHARACTER_DBF, LOG_DBF, CHARACTER_STR, LOG_STR )
#define	__SM_CODE_0729				// 유료 아이템 구조
#define	__SM_CODE_0729SAVE			// 유료 아이템 구조 저장
#define	__SSKILLINFLUENCE			// 스킬 인플런스 저장
#define	__XINFL1005					// 스킬인플루언스 타이머 단위 변경-뉴즈/월드/트랜스/코어
#define	__XINFL1011					// 스킬 인플런스 타플레이어도 시리얼라이즈. 클라/월드/트랜스.
#define	__S1008_BUG_MESSENGER		// World, Core, Trans( input Nuez Recompile )( SQL_DB MESSENGER_STR, MESSENGER ADD -> m_dwState )
#define	__S1004_ADDITEM				// World, Neuz, Trans
#define	__S0910_NEWITEM_LOG			// Trans, World
#define	__XSKILL0806				// 추가스킬 작업
#define	__XACCFUEL0708				// 가속연료 저장.
#define	__BUGFIX_TRANS1116			// 조인 캐시 참조시 개체 보호
#define	__Y0210
#define __Y0329
#define __Y0402_PROP
#define __Y0414_PROP
#define __Y0420_PROP
#define __Y0420_PROP_EXP

#define	__NEWATTACK0922				// 새로운 공격계산 //클라/월드/트랜스  // (스탯도 초기화해야함)
#define __NEWATTACK0922_VER2

#define	__X1014_PROP				// 클라/월드/트랜스.
#define	__VOPTEQUIP

// 12/28 패치
// 작업자 공통
#define		__11_MONTH_JOB_PRO			// XOPT0617은 뺄것 Neuz, World, Core, Trans ( 2차전직 ), 스킬컨버트, 태스크바컨버트. SQL_DB CHARACTER_TBL : m_dwSkillPoint 추가, Base Value : 0, CHARACTER_STR S1, U1
// xuzhu
#define		__XITEM0914					// 추가 아이템 능력 - 클라/월드/트랜스 프로퍼티 바뀜 
#define		__XSKILL1206				// 2차전직의 2단계 레벨 스킬들. 클라/월드/트랜스
#define		__V041123_ADDPROPLANG		// 프로퍼티에 랭귀지 추가 
#define		__OPTIMIZEMOVERITEM1203		// 카드, 큐브 제거	// 월드/클라/데이터베이스/코어
#define		__EXPEXPAND1104				// 경험치 변수 8BYTE 사용	// 클라/월드/데이터베이스/코어
//#define		__S0105_ACCOUNT_CACHE		// Character Cache -> Account Cache Change	Trans, World
#define     __GUILDQUEST0826
#define		__BUGFIX_TRANS0414			// 메모리와 DB사이의 

#define		_MULTI_LANGUAGE_			// IME작업
#define		__NPP_050308				// 클라/월드/코어/디비 
#define		__ACROBAT_0504				// 클라/월드/beast/Trans
#define		__ITEMNUM1025				// 아이템 개수 BYTE에서 short로 변경	// 클라/월드/데이터베이스/코어

#define		__V050322_CACHEQUEST
#define		__S1108_BACK_END_SYSTEM		// 백앤드시스템 Trans, World, Neuz
#define		__S0504_FLY					// 비행 룰 변경	Neuz/World/Trans/Core
#define		__S_DONGEON_0504			// Neuz/World/Trans/Beast
#define		__N_TRIGGER_AREASET_050203	// Nuez/World/Trans/Beast
#define		__XSKILL0425				// 아크로뱃 관련스킬 - 클라, 월드, 트랜스
#define		__PERIODIC_0513				// 주기적인 경험치 로그(트랜스)
// 05.06.07
#define		__J0601						// 감청	// 트랜스, 코어, 월드, 클라

#if	  defined(__INTERNALSERVER)	// 내부 사무실 테스트서버 

	#define		__VMULTILANG
	#define		__GUILDVOTE					// 길드 투표 
	#define		__XEFFECT1006				// 아이템 이펙트 바뀜. 물,바람,땅 속성 이펙트추가. - 클라/월드/트랜스
	#define		__S1201_NEW_SM_CODE			// Neuz, World, Trans, Core :: 새로운 유료화 아이템
	#define		__S0114_RELOADPRO			// 캐릭터 DB에서 읽어오기 : Neuz, Trans, login, World, Certifier, Account( ini : SKIP_TRACKING 추가 )
	
// 2005/05/23
	#define		__J0519						// 캐릭터 명 변경	- 트랜스, 코어, 로그인, 월드, 클라
	#define		__S050524_SM_ITEM			// 상용화 아이템
// 2005/06/09
	#define		__XITEMBUFF					// 아이템버프 클라/월드/트랜스/코어 - 스킬인플루언스 초기화필요/DB저장필요
	#define		__PIERCING_SM_TIME			// 아이템 기간제, 사용화, 피어싱( DB - Add ItemEtc, SendItem ) - 트랜스, 코어, 월드, 클라

#elif defined(__TESTSERVER)		// 외부 유저 테스트서버 

//	#define		__XOPT0617					// 아이템옵션관련 시리얼라이즈 바뀐것.
	#define		__NOTIFYSTART0706			// 런쳐에게 시작 알림 방식을 이벤트로  
	#define		__GUILDVOTE					// 길드 투표 
	#define		__XEFFECT1006

#elif defined(__MAINSERVER)		// 외부 본섭 

//	#define		__XOPT0617					// 아이템옵션관련 시리얼라이즈 바뀐것.
	#define		__SCHOOL0722				// 학교 대항전 이벤트 추가2
	#define		__SERVERBATTLE0828			// 서버별 대항전
	#define		__TOOMANY_PENDINGLOG1115

#endif	// end - 서버종류별 define 

#endif

// Apply supplied-database feature compatibility after every platform gate.
#include "DatabaseFeatureCompatibility.h"

#endif