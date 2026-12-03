#ifndef __VERSION_COMMON_H__
#define __VERSION_COMMON_H__

#define __ERRORTXT

// exception handler관련 
#define __TRANSFER_ERROR_TEXT		// 에러 텍스트를 서버로 보낸다.
#define __MINIMIZE_USE_OPTION		// COption클래스만을 단독 사용한다.
#define __PATCHVER2					// 
#define	ADDR_ACCUMULATOR			"211.33.142.133"		

// 필요에 따라서 주석문을 풀고 컴파일 해주세요. 
// 컴파일이 끝나면 undo check out하시면 됩니다.
#define LANG_KOR 0
#define LANG_ENG 1
#define LANG_JAP 2
#define LANG_CHI 3
#define LANG_THA 4
#define LANG_TWN 5
#define LANG_MAX 6


// 테스트용 
//	#define SERVER_ROOT		"flyff/aeonsoft/NeuroSpace/RESCLIENT_ENG"
//	#define	PATCHSEVER_URL	"web"


//#define __TESTSERVER
//#define __MAINSERVER
//#define __JAPAN
//#define __LANG_JPN_TEST
	//#define __LANG_THAI_TEST
	//#define __LANG_THAI_MEDIA
//#define __LANG_TAIWAN
    //#define __LANG_TAIWAN_PUBLICTEST
	//#define __LANG_TAIWAN_TEST
#define __LANG_ENG

#if	  defined(__TESTSERVER)		// 테섭 
	#define  __CURRENT_LANG LANG_KOR
	const int PATCH_VERSION = 24; 
	#define WEB_FIRST_PAGE	"http://www.flyff.com/news/news_list.asp"
	#define SERVER_ROOT		"flyff/NeuroSpace/TEST_RESCLIENT_KOR"
	#define PATCHSEVER_URL	"flyff.nefficient.co.kr"
	#define REGKEY_NAME		"SOFTWARE\\Aeonsoft\\Flyff Test"
	#define	HOME_LINK		"http://www.flyff.com"
	#define VERSION_NAME	"Kor"
	
#elif defined(__MAINSERVER)		// 외부 본섭
	#define  __CURRENT_LANG LANG_KOR
	const int PATCH_VERSION = 19;
	#define WEB_FIRST_PAGE	"http://www.flyff.com/news/news_list.asp"
	#define SERVER_ROOT		"flyff/NeuroSpace/RESCLIENT"
	#define PATCHSEVER_URL	"flyff.nefficient.co.kr"
	#define REGKEY_NAME		"SOFTWARE\\Aeonsoft\\Flyff"
	#define	HOME_LINK		"http://www.flyff.com"
	#define VERSION_NAME	"Kor"
	
#elif defined(__JAPAN)			// 외부 유저 테스트서버 
	#define  __CURRENT_LANG LANG_JAP
	#define __HANGAME0307
	const int PATCH_VERSION = 18;
	#define WEB_FIRST_PAGE	"http://www.flyff.jp/info/news/info_list.asp?domain=flyff.jp"
	#define SERVER_ROOT		"NEUROSPACE/TEST_RESCLIENT_JPN"
	#define PATCHSEVER_URL	"edsb.excite.co.jp"
	#define REGKEY_NAME		"SOFTWARE\\Aeonsoft\\FlyffJapan"
	#define	HOME_LINK		"http://www.flyff.jp"
	#define VERSION_NAME	"Japan"

#elif defined(__LANG_THAI)		// 외부 유저 테스트서버 
	#define  __CURRENT_LANG LANG_THA
	const int PATCH_VERSION = 22;
	#define WEB_FIRST_PAGE	"http://www.flyffonline.in.th/update_patch.html"
	#define SERVER_ROOT		"NEUROSPACE/RES_CLIENT_THA"

	#ifdef __LANG_THAI_TEST
		#define PATCHSEVER_URL	"203.155.73.245"	// TEST_THAI
		#define REGKEY_NAME		"SOFTWARE\\Aeonsoft\\FlyffThaiTest"
	#else // __LANG_THAI_TEST
		#ifdef __LANG_THAI_MEDIA
			#define PATCHSEVER_URL	"203.195.98.8"		// THAI_MEDIA
			#define REGKEY_NAME		"SOFTWARE\\Aeonsoft\\FlyffThaiMedia"
		#else // __LANG_THAI_MEDIA
			#define PATCHSEVER_URL	"patch.flyffonline.in.th"		// THAI
			#define REGKEY_NAME		"SOFTWARE\\Aeonsoft\\FlyffThai"
		#endif // __LANG_THAI_MEDIA
	#endif // __LANG_THAI_TEST
	#define	HOME_LINK		"http://www.flyffonline.in.th"
	#define VERSION_NAME	"Thai"

#elif defined(__LANG_TAIWAN)		// 대만
	#define  __CURRENT_LANG LANG_TWN
	const int PATCH_VERSION = 13;
	#define WEB_FIRST_PAGE	"http://www.flyff.com.tw/news/patch.asp"
	#define SERVER_ROOT		"NeuroSpace/RESCLIENT"

	#if   defined(__LANG_TAIWAN_TEST)			 // 테섭 
		#define PATCHSEVER_URL	"211.20.183.35"
		#define REGKEY_NAME		"SOFTWARE\\Aeonsoft\\FlyffTaiwanTest"
	#elif defined(__LANG_TAIWAN_PUBLICTEST)		 // 외부 오픈 
		#define PATCHSEVER_URL	""
		#define REGKEY_NAME		""
	#else                                        // 정섭 
		#define PATCHSEVER_URL	"download2.flyff.com.tw" 
		#define REGKEY_NAME		"SOFTWARE\\Aeonsoft\\FlyffTaiwan"
	#endif // !__LANG_TAIWAN_TEST

	#define	HOME_LINK		"www.flyff.com.tw"
	#define VERSION_NAME	"Taiwan"

#elif defined(__LANG_ENG)
	#define  __CURRENT_LANG LANG_ENG
	const int PATCH_VERSION = 12;  
	#define WEB_FIRST_PAGE	"http://english.flyff.com/news/news_launcher_notice_list.asp"
	#define SERVER_ROOT		"aeonsoft/NeuroSpace/RESCLIENT_ENG"
	#define PATCHSEVER_URL	"aeonsoft.nefficient.com"
	#define REGKEY_NAME		"SOFTWARE\\Aeonsoft\\FlyffEng"
	#define	HOME_LINK		"http://english.flyff.com"
	#define VERSION_NAME	""
#else

	#error COMPILE TARGET MUST BE DEFINED. 

#endif	// end - 서버종류별 define 

#endif // VERSION_COMMON_H
