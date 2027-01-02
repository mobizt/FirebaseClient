/*
 * uzlib  -  tiny deflate/inflate library (deflate, gzip, zlib)
 *
 * Copyright (c) 2014-2018 by Paul Sokolovsky
 */

#ifndef UZLIB_CONF_H_INCLUDED
#define UZLIB_CONF_H_INCLUDED

#ifndef UZLIB_CONF_DEBUG_LOG
/* Debug logging level 0, 1, 2, etc. */
#define UZLIB_CONF_DEBUG_LOG 0
#endif

#ifndef UZLIB_CONF_PARANOID_CHECKS
/* Perform extra checks on the input stream, even if they aren't proven
   to be strictly required (== lack of them wasn't proven to lead to
   crashes). */
#define UZLIB_CONF_PARANOID_CHECKS 0
#endif

#ifndef UZLIB_CONF_USE_MEMCPY
/* Use memcpy() for copying data out of LZ window or uncompressed blocks,
   instead of doing this byte by byte. For well-compressed data, this
   may noticeably increase decompression speed. But for less compressed,
   it can actually deteriorate it (due to the fact that many memcpy()
   implementations are optimized for large blocks of data, and have
   too much overhead for short strings of just a few bytes). */
#define UZLIB_CONF_USE_MEMCPY 0
#endif

/*
 * Altered for FirebaseClient library:
 * The public symbols are prefixed to avoid the multiple definition error
 * when the sketch also uses another library that includes uzlib.
 * Only the decompression (gzip) sources are included.
 */
#define uzlib_init firebase_uzlib_init
#define uzlib_uncompress_init firebase_uzlib_uncompress_init
#define uzlib_uncompress firebase_uzlib_uncompress
#define uzlib_uncompress_chksum firebase_uzlib_uncompress_chksum
#define uzlib_zlib_parse_header firebase_uzlib_zlib_parse_header
#define uzlib_gzip_parse_header firebase_uzlib_gzip_parse_header
#define uzlib_get_byte firebase_uzlib_get_byte
#define uzlib_compress firebase_uzlib_compress
#define uzlib_adler32 firebase_uzlib_adler32
#define uzlib_crc32 firebase_uzlib_crc32

#endif /* UZLIB_CONF_H_INCLUDED */
