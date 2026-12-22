#ifndef _DARLING_LIBRESOLV_MD5_H_
#define _DARLING_LIBRESOLV_MD5_H_

// Apple's md5.h is not public; hmac_link.c only needs these names for CommonCrypto's MD5.
#include <CommonCrypto/CommonDigest.h>

#define MD5_CTX CC_MD5_CTX
#define MD5Init CC_MD5_Init
#define MD5Update CC_MD5_Update
#define MD5Final CC_MD5_Final

#endif
