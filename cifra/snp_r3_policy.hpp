// SPDX-License-Identifier: BSD-3-Clause
#pragma once
#include <cstddef>
#include <cstdint>

namespace cifra { namespace snp {
// Precondition only. Call on an independently authenticated report; neither
// this function nor a signed report proves DMA exclusivity of physical pages.
inline bool r3_launch_policy(const uint8_t* report,std::size_t size){
    if(!report||size!=1184)return false;
    auto le=[&](std::size_t at,unsigned n){
        uint64_t x=0;for(unsigned i=0;i<n;++i)x|=uint64_t(report[at+i])<<(8*i);return x;
    };
    const uint64_t policy=le(8,8), platform=le(0x40,8);
    constexpr uint64_t page_swap_disabled=UINT64_C(1)<<25;
    constexpr uint64_t migrate_debug_cxl=(UINT64_C(1)<<18)|(UINT64_C(1)<<19)|(UINT64_C(1)<<21);
    constexpr uint64_t trusted_io_enabled=UINT64_C(1)<<7;
    return le(0,4)==3 && le(0x30,4)==0 && (policy&(UINT64_C(1)<<17)) &&
           (policy&page_swap_disabled) && !(policy&migrate_debug_cxl) &&
           !(platform&trusted_io_enabled);
}
}}
