/* Compatibility header for the original tinf lib/older versions of uzlib.
   Note: may be removed in the future, please migrate to uzlib.h. */
#include "uzlib.h"

/*
 * Altered for FirebaseClient library:
 * The internal global symbols are prefixed to avoid the multiple definition error
 * when the sketch also uses another library that includes uzlib.
 * This header is included by the uzlib sources only.
 */
#define tinf_get_le_uint32 firebase_tinf_get_le_uint32
#define tinf_get_be_uint32 firebase_tinf_get_be_uint32
#define tinf_skip_bytes firebase_tinf_skip_bytes
#define tinf_get_uint16 firebase_tinf_get_uint16
#define clcidx firebase_uzlib_clcidx
#define length_bits firebase_uzlib_length_bits
#define length_base firebase_uzlib_length_base
#define dist_bits firebase_uzlib_dist_bits
#define dist_base firebase_uzlib_dist_base
