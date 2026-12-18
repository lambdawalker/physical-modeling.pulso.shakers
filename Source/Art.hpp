// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
#include "vendor/pulso/art/include/pulso/art/shakers.hpp"
namespace semilla {
namespace art=pulso::art::shakers;
inline void appearance(art::Rattle& h,int id,int side) {
    // Product finish choices. The dimensions are relative visual estimates.
    using F=art::Form;
    constexpr F forms[]={F::Maraca,F::Mini,F::Beaded,F::Egg,F::Shekere,
                         F::Caxixi,F::Tube,F::DoubleTube,F::Cabasa};
    constexpr float scales[]={.77f,.97f,1,.91f,1,.88f,.76f,1,.94f,1,.92f,.75f,1,1,1,.87f};
    constexpr unsigned paint[]={0x313941,0xd39148,0x86482c,0xe3a74d,0xf5cb7c,0xff6950,0x26b8bd,
                                 0x9cb1bd,0xd7482a,0xf39136,0x24b3a1,0xb65ace,0xe2d6c1,0xea9c50,0xb2c4cb,0x647b87};
    h.form=forms[int(profiles[id].shape)]; h.size=scales[id]; h.finish=paint[id];
    h.band=side?0xbc4021:0x125950;
}
} // namespace semilla
