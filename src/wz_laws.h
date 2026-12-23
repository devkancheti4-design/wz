/* wz_laws.h -- machine-authored, proven lanes (integer program synthesis). int32, compile with -fwrapv. */
#include <stdint.h>
static inline int32_t L_CALL(int32_t x) { return ((1 + ((x - 232) >> 31)) - ((x + (232 ^ 254)) >> 8)); }
static inline int32_t L_PRN(int32_t x) { return (((x - 32) >> 31) - ((x - 127) >> 31)); }
static inline int32_t L_WSP(int32_t x) { return ((1 - (((x ^ 13) - 1) >> 31)) + ((1 - (10 ^ (x + 1))) >> 31)); }
static inline int32_t L_IN24(int32_t x) { return ((1 + (x >> 31)) + ((0 - (x >> 24)) >> 31)); }
static inline int32_t L_NEG(int32_t x) { return (0 - (x >> 31)); }
static inline int32_t L_H0B(int32_t x) { return (((x & (x - 112)) >> 6) ^ (1 + (2 | ((x - 88) >> 31)))); }
static inline int32_t L_TXB(int32_t x) { return (1 + ((x - 230) >> 31)); }
static inline int32_t L_GAIN(int32_t x) { return (1 + ((x - 8) >> 31)); }
static inline int32_t L_E8B(int32_t x) { return (1 + ((x - 8) >> 31)); }
static inline int32_t L_CTXB(int32_t x) { return (1 + ((x - 32) >> 31)); }
static inline int32_t L_BIG(int32_t x) { return (1 + ((x - 8) >> 31)); }
static inline int32_t L_TXT(int32_t x) { return L_PRN(x) | L_WSP(x); }
static inline int32_t L_ROUTE(int32_t s) {
    int32_t x = s & 3;
    switch (s >> 2) {
    case 0: return (((1 - (x & (x >> 1))) + (24 & (1 + (1 - x)))));
    case 1: return 1;
    case 2: return (((x & 1) + (17 & (x - 1))));
    case 3: return 1;
    case 4: return 1;
    case 5: return 1;
    case 6: return (((0 - (17 & (x << 4))) + (1 | (17 & (x - 17)))));
    case 7: return 1;
    case 8: return (((1 + (x | 1)) - (x ^ (x >> 1))));
    case 9: return (((x & (x + x)) - (x + (x - 5))));
    case 10: return (((x & 1) + (17 & (x - 1))));
    case 11: return 1;
    case 12: return 1;
    case 13: return 1;
    case 14: return (((0 - (17 & (x << 4))) + (1 | (17 & (x - 17)))));
    case 15: return 1;
    case 16: return 1;
    case 17: return 1;
    case 18: return 1;
    case 19: return 1;
    case 20: return 1;
    case 21: return 1;
    case 22: return 1;
    case 23: return 1;
    case 24: return 1;
    case 25: return 1;
    case 26: return 1;
    case 27: return 1;
    case 28: return 1;
    case 29: return 1;
    case 30: return 1;
    case 31: return 1;
    case 32: return (((1 - (x & (x >> 1))) + (24 & (1 + (1 - x)))));
    case 33: return (((1 - x) + (x | (x >> 1))));
    case 34: return 1;
    case 35: return 1;
    case 36: return 1;
    case 37: return 1;
    case 38: return 1;
    case 39: return 1;
    case 40: return 1;
    case 41: return 1;
    case 42: return 1;
    case 43: return 1;
    case 44: return 1;
    case 45: return 1;
    case 46: return 1;
    case 47: return 1;
    case 48: return ((((x & (x + 1)) << 2) - (x | (~(x >> 1)))));
    case 49: return 1;
    case 50: return 1;
    case 51: return 1;
    case 52: return 1;
    case 53: return 1;
    case 54: return 1;
    case 55: return 1;
    case 56: return 1;
    case 57: return 1;
    case 58: return 1;
    case 59: return 1;
    case 60: return 1;
    case 61: return 1;
    case 62: return 1;
    case 63: return 1;
    } return 1; }
