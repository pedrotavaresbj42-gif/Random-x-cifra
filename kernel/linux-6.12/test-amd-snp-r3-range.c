#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef uint64_t u64;
#include "rx-snp-r3-range.h"
int main(void)
{
	assert(rx_snp_r3_contains(4096, 8192, 4096, 8192));
	assert(rx_snp_r3_contains(4096, 8192, 8192, 4096));
	assert(!rx_snp_r3_contains(4096, 8192, 0, 8192));
	assert(!rx_snp_r3_contains(4096, 8192, 8192, 4097));
	assert(!rx_snp_r3_contains(4096, 8192, 12288, 1));
	assert(!rx_snp_r3_contains(4096, 8192, 4096, 0));
	assert(!rx_snp_r3_contains(4096, 0, 4096, 1));
	assert(!rx_snp_r3_contains(UINT64_MAX-4095, 8192, UINT64_MAX-4095, 1));
	assert(rx_snp_r3_contains(UINT64_MAX-4095, 4096, UINT64_MAX, 1));
	puts("PASS: 9 limites da reserva AMD R3");
	return 0;
}
