#include "bits.h"

#include <string.h>

int64_t zane_encoding_float_bits(double value) {
	int64_t bits;
	memcpy(&bits, &value, sizeof bits);
	return bits;
}

int32_t zane_encoding_f32_bits(float value) {
	int32_t bits;
	memcpy(&bits, &value, sizeof bits);
	return bits;
}

double zane_encoding_float_from_bits(int64_t bits) {
	double value;
	memcpy(&value, &bits, sizeof value);
	return value;
}

float zane_encoding_f32_from_bits(int32_t bits) {
	float value;
	memcpy(&value, &bits, sizeof value);
	return value;
}
