#ifndef _DEVICE_FILE_H_
#define _DEVICE_FILE_H_

#include <linux/compiler.h>             /* __must_check */

__must_check int register_device(void); /* 0 if ok*/
void unregister_device(void);

#define NMPUNIT_CADR 0x40000000
#define NMPUNIT_CSZE 0x1000

#define NMPUNIT_AWRI NMPUNIT_CADR
#define NMPUNIT_SWRI 0x30				// 6 8-byte registers to write

#define NMPUNIT_AREA (NMPUNIT_CADR + NMPUNIT_SWRI)
#define NMPUNIT_SREA 0x10				// 2 8-byte registers to read

#endif // _DEVICE_FILE_H_
