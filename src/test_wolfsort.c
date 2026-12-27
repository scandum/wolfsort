// Regression and edge-case tests for wolfsort (C and C++ compatible).
// Compile: gcc -O2 -Wall -Wextra -fsanitize=address,undefined src/test_wolfsort.c -o test_wolfsort

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wolfsort.h"

static int cmp_u64(const void *a, const void *b)
{
	unsigned long long x = *(const unsigned long long *) a;
	unsigned long long y = *(const unsigned long long *) b;
	return (x > y) - (x < y);
}

static int cmp_i64(const void *a, const void *b)
{
	long long x = *(const long long *) a;
	long long y = *(const long long *) b;
	return (x > y) - (x < y);
}

static int cmp_u32(const void *a, const void *b)
{
	unsigned int x = *(const unsigned int *) a;
	unsigned int y = *(const unsigned int *) b;
	return (x > y) - (x < y);
}

static int cmp_i32(const void *a, const void *b)
{
	int x = *(const int *) a;
	int y = *(const int *) b;
	return (x > y) - (x < y);
}

static int cmp_i16(const void *a, const void *b)
{
	short x = *(const short *) a;
	short y = *(const short *) b;
	return (x > y) - (x < y);
}

static int cmp_u16(const void *a, const void *b)
{
	unsigned short x = *(const unsigned short *) a;
	unsigned short y = *(const unsigned short *) b;
	return (x > y) - (x < y);
}

static int cmp_i8(const void *a, const void *b)
{
	signed char x = *(const signed char *) a;
	signed char y = *(const signed char *) b;
	return (x > y) - (x < y);
}

static int cmp_u8(const void *a, const void *b)
{
	unsigned char x = *(const unsigned char *) a;
	unsigned char y = *(const unsigned char *) b;
	return (x > y) - (x < y);
}

static uint64_t next_u64(uint64_t *state)
{
	uint64_t s = *state;
	s ^= s << 13;
	s ^= s >> 7;
	s ^= s << 17;
	*state = s;
	return s;
}

static void check_u64_truncation(void)
{
	const size_t sizes[] = { 200, 1000, 10000 };
	const unsigned long long spans[] = {
		(1ULL << 32) + 1ULL,
		(1ULL << 33) + 12345ULL,
		(1ULL << 40) + 99991ULL,
		UINT64_MAX
	};
	uint64_t rng = 0x123456789abcdef0ULL;

	for (size_t si = 0 ; si < sizeof(sizes) / sizeof(sizes[0]) ; si++)
	{
		size_t n = sizes[si];
		unsigned long long *a = (unsigned long long *) malloc(n * sizeof(unsigned long long));
		unsigned long long *b = (unsigned long long *) malloc(n * sizeof(unsigned long long));
		unsigned long long *ref = (unsigned long long *) malloc(n * sizeof(unsigned long long));

		for (size_t ri = 0 ; ri < sizeof(spans) / sizeof(spans[0]) ; ri++)
		{
			unsigned long long span = spans[ri];
			for (size_t i = 0 ; i < n ; i++)
			{
				unsigned long long v = next_u64(&rng);
				if (span != UINT64_MAX)
				{
					v %= span;
				}
				a[i] = b[i] = ref[i] = v;
			}
			wolfsort(a, n, sizeof(unsigned long long), cmp_u64);
			wolfsort_prim(b, n, 9);
			qsort(ref, n, sizeof(unsigned long long), cmp_u64);

			if (memcmp(a, ref, n * sizeof(unsigned long long)) != 0 ||
			    memcmp(b, ref, n * sizeof(unsigned long long)) != 0)
			{
				fprintf(stderr, "FAIL u64 truncation test n=%zu span=%llu\n", n, span);
				exit(1);
			}
		}
		free(a);
		free(b);
		free(ref);
	}
}

static void check_signed_full_range(void)
{
	size_t n = 1000;
	uint64_t rng = 0xfedcba9876543210ULL;

	// int32 full range including INT_MIN and INT_MAX
	{
		int *a = (int *) malloc(n * sizeof(int));
		int *ref = (int *) malloc(n * sizeof(int));
		for (size_t i = 0 ; i < n ; i++)
		{
			a[i] = ref[i] = (int) (uint32_t) next_u64(&rng);
		}
		a[0] = ref[0] = INT_MIN;
		a[1] = ref[1] = INT_MAX;
		a[2] = ref[2] = INT_MIN + 1;
		a[3] = ref[3] = INT_MAX - 1;
		wolfsort_int32(a, n, NULL);
		qsort(ref, n, sizeof(int), cmp_i32);
		if (memcmp(a, ref, n * sizeof(int)) != 0)
		{
			fprintf(stderr, "FAIL int32 full range\n");
			exit(1);
		}
		free(a);
		free(ref);
	}

	// int64 full range including LLONG_MIN and LLONG_MAX
	{
		long long *a = (long long *) malloc(n * sizeof(long long));
		long long *ref = (long long *) malloc(n * sizeof(long long));
		for (size_t i = 0 ; i < n ; i++)
		{
			a[i] = ref[i] = (long long) next_u64(&rng);
		}
		a[0] = ref[0] = LLONG_MIN;
		a[1] = ref[1] = LLONG_MAX;
		a[2] = ref[2] = LLONG_MIN + 1;
		a[3] = ref[3] = LLONG_MAX - 1;
		wolfsort_int64(a, n, NULL);
		qsort(ref, n, sizeof(long long), cmp_i64);
		if (memcmp(a, ref, n * sizeof(long long)) != 0)
		{
			fprintf(stderr, "FAIL int64 full range\n");
			exit(1);
		}
		free(a);
		free(ref);
	}

	// short (signed and unsigned) full range with small and large nmemb
	const size_t ns[] = { 133, 200, 1000 };
	for (size_t si = 0 ; si < sizeof(ns) / sizeof(ns[0]) ; si++)
	{
		size_t m = ns[si];
		short *a = (short *) malloc(m * sizeof(short));
		short *ref = (short *) malloc(m * sizeof(short));
		unsigned short *ua = (unsigned short *) malloc(m * sizeof(unsigned short));
		unsigned short *uref = (unsigned short *) malloc(m * sizeof(unsigned short));
		for (size_t i = 0 ; i < m ; i++)
		{
			uint16_t v = (uint16_t) next_u64(&rng);
			a[i] = ref[i] = (short) v;
			ua[i] = uref[i] = v;
		}
		a[0] = ref[0] = SHRT_MIN;
		a[1] = ref[1] = SHRT_MAX;
		ua[0] = uref[0] = 0;
		ua[1] = uref[1] = USHRT_MAX;
		wolfsort(a, m, sizeof(short), cmp_i16);
		qsort(ref, m, sizeof(short), cmp_i16);
		wolfsort(ua, m, sizeof(unsigned short), cmp_u16);
		qsort(uref, m, sizeof(unsigned short), cmp_u16);
		if (memcmp(a, ref, m * sizeof(short)) != 0 ||
		    memcmp(ua, uref, m * sizeof(unsigned short)) != 0)
		{
			fprintf(stderr, "FAIL 16-bit full range n=%zu\n", m);
			exit(1);
		}
		free(a); free(ref); free(ua); free(uref);
	}

	// char (signed and unsigned) full range with nmemb < 256 and nmemb > 256
	for (size_t si = 0 ; si < sizeof(ns) / sizeof(ns[0]) ; si++)
	{
		size_t m = ns[si];
		signed char *a = (signed char *) malloc(m);
		signed char *ref = (signed char *) malloc(m);
		unsigned char *ua = (unsigned char *) malloc(m);
		unsigned char *uref = (unsigned char *) malloc(m);
		for (size_t i = 0 ; i < m ; i++)
		{
			unsigned char v = (unsigned char) next_u64(&rng);
			a[i] = ref[i] = (signed char) v;
			ua[i] = uref[i] = v;
		}
		a[0] = ref[0] = SCHAR_MIN;
		a[1] = ref[1] = SCHAR_MAX;
		ua[0] = uref[0] = 0;
		ua[1] = uref[1] = UCHAR_MAX;
		wolfsort(a, m, sizeof(char), cmp_i8);
		qsort(ref, m, sizeof(char), cmp_i8);
		wolfsort(ua, m, sizeof(char), cmp_u8);
		qsort(uref, m, sizeof(char), cmp_u8);
		if (memcmp(a, ref, m) != 0 || memcmp(ua, uref, m) != 0)
		{
			fprintf(stderr, "FAIL 8-bit full range n=%zu\n", m);
			exit(1);
		}
		free(a); free(ref); free(ua); free(uref);
	}
}

static void check_small_range_underflow_and_edges(void)
{
	// Previously triggered limit == 0 and heap-buffer-underflow in partial_backward_merge
	const size_t ns[] = { 0, 1, 2, 31, 32, 33, 132, 133, 200, 1000, 4096 };
	const unsigned int mods[] = { 1, 2, 16, 100, 255, 256, 1000, 5000, 65535, 65536, 1000000 };
	uint64_t rng = 0xdeadbeefcafebabeULL;

	for (size_t ni = 0 ; ni < sizeof(ns) / sizeof(ns[0]) ; ni++)
	{
		size_t n = ns[ni];
		unsigned int *a = (unsigned int *) malloc((n ? n : 1) * sizeof(unsigned int));
		unsigned int *ref = (unsigned int *) malloc((n ? n : 1) * sizeof(unsigned int));

		for (size_t mi = 0 ; mi < sizeof(mods) / sizeof(mods[0]) ; mi++)
		{
			unsigned int m = mods[mi];
			for (size_t i = 0 ; i < n ; i++)
			{
				a[i] = ref[i] = (unsigned int) (next_u64(&rng) % m);
			}
			wolfsort(a, n, sizeof(unsigned int), cmp_u32);
			if (n > 1)
			{
				qsort(ref, n, sizeof(unsigned int), cmp_u32);
			}
			if (n > 0 && memcmp(a, ref, n * sizeof(unsigned int)) != 0)
			{
				fprintf(stderr, "FAIL u32 edge n=%zu mod=%u\n", n, m);
				exit(1);
			}
		}
		free(a);
		free(ref);
	}
}

int main(void)
{
	check_u64_truncation();
	check_signed_full_range();
	check_small_range_underflow_and_edges();
	printf("All wolfsort regression tests passed.\n");
	return 0;
}
