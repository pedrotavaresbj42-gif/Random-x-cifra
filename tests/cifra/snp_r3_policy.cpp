#include "snp_r3_policy.hpp"
#include <array>
#include <cassert>
#include <cstdio>
int main(){
    std::array<uint8_t,1184> report{};
    auto eligible=[&](){return cifra::snp::r3_launch_policy(report.data(),report.size());};
    report[0]=3;report[10]=2;report[11]=2;
    assert(eligible());
    for(auto bit:{18u,19u,21u}){
        report[8+bit/8]^=1u<<(bit%8);assert(!eligible());
        report[8+bit/8]^=1u<<(bit%8);assert(eligible());
    }
    report[0x40]=128;assert(!eligible());report[0x40]=0;
    report[0x30]=1;assert(!eligible());report[0x30]=0;
    report[11]=0;assert(!eligible());report[11]=2;
    report[10]=0;assert(!eligible());report[10]=2;
    report[0]=2;assert(!eligible());report[0]=3;
    assert(!cifra::snp::r3_launch_policy(report.data(),report.size()-1));
    assert(!cifra::snp::r3_launch_policy(nullptr,report.size()));
    std::puts("PASS: precondições AMD R3; nenhum laudo bruto autoriza alocação.");
}
