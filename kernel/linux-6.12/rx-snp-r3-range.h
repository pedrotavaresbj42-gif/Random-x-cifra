/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _RX_SNP_R3_RANGE_H
#define _RX_SNP_R3_RANGE_H
/* Use subtraction to avoid an addition wrapping at the end of RAM. */
static inline bool rx_snp_r3_contains(u64 base, u64 length, u64 start,
				      u64 bytes)
{
	u64 offset;

	if (!bytes || !length || start < base || base > ~(u64)0 - (length - 1))
		return false;
	offset = start - base;
	return offset < length && bytes <= length - offset;
}
#endif
