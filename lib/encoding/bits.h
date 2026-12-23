#include <zane_ffi.h>

/* The bits of a floating-point number, which Zane has no operation for. */
int64_t zane_encoding_float_bits(double value);
int32_t zane_encoding_f32_bits(float value);
double zane_encoding_float_from_bits(int64_t bits);
float zane_encoding_f32_from_bits(int32_t bits);
