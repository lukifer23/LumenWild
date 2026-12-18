// GPL-2.0-or-later. Compare two real PPSSPP vertex decoder builds on ARM Linux.
#include "GPU/Common/VertexDecoderCommon.h"
#include "GPU/GPUState.h"
#include "Core/HDRemaster.h"
#include "Common/Data/Convert/ColorConv.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>
#include <time.h>

using Decode = void(const u8 *, u8 *, int, const UVScale *);
extern "C" Decode original_gow, original_gta;
extern Decode VtxDec_Tu16_C8888_Pfloat, VtxDec_Tu8_C5551_Ps16;

static u8 *boundary() {
	const long page = sysconf(_SC_PAGESIZE);
	auto p = static_cast<u8 *>(mmap(nullptr, page * 2, PROT_READ | PROT_WRITE,
		MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
	if (p == MAP_FAILED || mprotect(p + page, page, PROT_NONE))
		abort();
	return p + page;
}

static long long now() {
	timespec ts;
	clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
	return ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static void check(const char *name, Decode *reference, Decode *candidate, int input, int output) {
	u8 *inEnd = boundary(), *outEnd = boundary();
	alignas(16) u8 src[4096] = {}, expected[4096];
	UVScale scale{1.234f, -0.745f, -3.25f, 0.125f};
	int cases = 0;
	for (int mode = 0; mode < 8; ++mode) {
		g_DoubleTextureCoordinates = mode & 1;
		for (auto &byte : src)
			byte = mode & 2 ? 255 : rand() & 255;
		for (int n = 0; n <= 128; ++n) {
			memset(expected, 0x5a, sizeof(expected));
			gstate_c.vertexFullAlpha = !(mode & 4);
			reference(src, expected, n, &scale);
			// Use PPSSPP's scalar reference for 5551 expansion. The old
			// ARM pair decoder shifts left instead of replicating high bits.
			if (input == 10) {
				for (int k = 0; k < n; ++k) {
					u16 packed;
					memcpy(&packed, src + k * input + 2, sizeof(packed));
					u32 rgba = RGBA5551ToRGBA8888(packed);
					memcpy(expected + k * output + 8, &rgba, sizeof(rgba));
				}
			}
			bool alpha = gstate_c.vertexFullAlpha;
			auto in = inEnd - n * input;
			auto out = outEnd - n * output;
			memcpy(in, src, n * input);
			memset(out, 0xa5, n * output);
			gstate_c.vertexFullAlpha = !(mode & 4);
			candidate(in, out, n, &scale);
			if (memcmp(out, expected, n * output) || alpha != gstate_c.vertexFullAlpha) {
				printf("%s mismatch mode %d n %d\n", name, mode, n);
				exit(1);
			}
			++cases;
		}
	}
	for (auto &byte : src)
		byte = rand() & 255;
	printf("%s %d guard-page comparisons passed\n", name, cases);
	for (int trial = 0; trial < 4; ++trial) {
		for (int j = 0; j < 2; ++j) {
			bool old = (trial ^ j) & 1;
			auto fn = old ? reference : candidate;
			auto start = now();
			for (int i = 0; i < 8000; ++i)
				fn(src, expected, 128, &scale);
			printf("%s %.2f ns/vertex\n", old ? "original" : "candidate", (now()-start) / 1024000.0);
		}
	}
}

int main() {
	check("GoW", original_gow, VtxDec_Tu16_C8888_Pfloat, 24, 28);
	check("GTA", original_gta, VtxDec_Tu8_C5551_Ps16, 10, 24);
}
