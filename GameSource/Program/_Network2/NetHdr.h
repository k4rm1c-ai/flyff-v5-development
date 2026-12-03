#ifndef __NETHDR_H__
#define __NETHDR_H__

#ifdef __FV5_ISOLATED_PORTS
#define PORT_WORLDSERVER (u_short)32302
#else
#define PORT_WORLDSERVER	(u_short)2002
#endif

#endif	// __NETHDR_H__