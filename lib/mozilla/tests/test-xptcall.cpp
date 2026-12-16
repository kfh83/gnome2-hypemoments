/* Regression test for x86_64 XPTC_InvokeByIndex with stack arguments and floats. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct nsXPTCVariant {
	union {
		int8_t i8;
		int16_t i16;
		int32_t i32;
		int64_t i64;
		uint8_t u8;
		uint16_t u16;
		uint32_t u32;
		uint64_t u64;
		float f;
		double d;
		int32_t b;
		char c;
		uint16_t wc;
		void *p;
	} val;
	void *ptr;
	uint8_t type;
	uint8_t flags;
	uint8_t pad[6];
};

enum {
	T_I32 = 2,
	T_I64 = 3,
	T_FLOAT = 8,
	T_DOUBLE = 9,
	T_PSTRING = 14,
};

class TestTarget {
public:
	virtual ~TestTarget() {}
	virtual uint32_t Reserved1() { return 0; }
	virtual uint32_t Reserved2() { return 0; }
	virtual uint32_t ManyIntArgs(int64_t a1, int64_t a2, int64_t a3, int64_t a4,
	                             int64_t a5, int64_t a6, int64_t a7, int64_t a8,
	                             const char *s9) {
		if (a1 != 1 || a2 != 2 || a3 != 3 || a4 != 4 ||
		    a5 != 5 || a6 != 6 || a7 != 7 || a8 != 8 ||
		    !s9 || strcmp(s9, "hello-stack") != 0) {
			fprintf(stderr, "ManyIntArgs mismatch: %ld %ld %ld %ld %ld %ld %ld %ld %p\n",
			        (long)a1, (long)a2, (long)a3, (long)a4,
			        (long)a5, (long)a6, (long)a7, (long)a8, (const void *)s9);
			return 1;
		}
		return 0;
	}
	virtual uint32_t FloatArgs(float f1, double d2, int32_t i3,
	                           double d4, double d5, double d6, double d7,
	                           double d8, double d9, double d10) {
		if (fabsf(f1 - 1.5f) > 1e-5f || fabs(d2 - 2.25) > 1e-9 || i3 != 42 ||
		    fabs(d4 - 4.0) > 1e-9 || fabs(d5 - 5.0) > 1e-9 || fabs(d6 - 6.0) > 1e-9 ||
		    fabs(d7 - 7.0) > 1e-9 || fabs(d8 - 8.0) > 1e-9 ||
		    fabs(d9 - 9.5) > 1e-9 || fabs(d10 - 10.5) > 1e-9) {
			fprintf(stderr, "FloatArgs mismatch: %f %f %d %f %f\n", f1, d2, i3, d9, d10);
			return 2;
		}
		return 0;
	}
};

extern "C" uint32_t XPTC_InvokeByIndex(void *that, uint32_t methodIndex,
                                       uint32_t paramCount, nsXPTCVariant *params);

int main() {
	TestTarget target;
	/* Note: virtual destructor occupies 2 vtable slots in Itanium C++ ABI (complete + deleting). */
	nsXPTCVariant ints[9];
	memset(ints, 0, sizeof(ints));
	for (int i = 0; i < 8; i++) {
		ints[i].val.i64 = i + 1;
		ints[i].type = T_I64;
	}
	ints[8].val.p = (void *)"hello-stack";
	ints[8].type = T_PSTRING;
	if (XPTC_InvokeByIndex(&target, 4, 9, ints) != 0)
		return 1;

	nsXPTCVariant floats[10];
	memset(floats, 0, sizeof(floats));
	floats[0].val.f = 1.5f;  floats[0].type = T_FLOAT;
	floats[1].val.d = 2.25;  floats[1].type = T_DOUBLE;
	floats[2].val.i32 = 42;  floats[2].type = T_I32;
	floats[3].val.d = 4.0;   floats[3].type = T_DOUBLE;
	floats[4].val.d = 5.0;   floats[4].type = T_DOUBLE;
	floats[5].val.d = 6.0;   floats[5].type = T_DOUBLE;
	floats[6].val.d = 7.0;   floats[6].type = T_DOUBLE;
	floats[7].val.d = 8.0;   floats[7].type = T_DOUBLE;
	floats[8].val.d = 9.5;   floats[8].type = T_DOUBLE;
	floats[9].val.d = 10.5;  floats[9].type = T_DOUBLE;
	if (XPTC_InvokeByIndex(&target, 5, 10, floats) != 0)
		return 2;

	return 0;
}
