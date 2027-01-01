// Visual-only snapshot across the supported retail Peacekeeper's shader rebuild.
// No object status, model conditions, animation selection, RNG or simulation writes.
#ifndef FL_FROZEN_APPEARANCE_H
#define FL_FROZEN_APPEARANCE_H
#include <cstdint>
#include <cstring>

struct FlFrozenAppearance {
    static const unsigned capacity=256;
    unsigned count=0, hidden=0;
    std::uint32_t key[capacity]={}, opacity[capacity]={};
    // A retail HTree bone occupies 72 bytes; key +0, evaluated opacity +64.
    bool capture(const unsigned char* bones, unsigned n) {
        count=hidden=0;
        if(!bones || n<2 || n>capacity) return false;
        for(unsigned i=0;i<n;++i) {
            std::memcpy(&key[i],bones+72*i,4);
            std::memcpy(&opacity[i],bones+72*i+64,4);
            float alpha;std::memcpy(&alpha,&opacity[i],4);
            // Retail W3D Visibility is signed. Shotgun idle and run use -1
            // on SHIELD, while mode switches can have intermediate values.
            if(!(alpha>=-1.0f && alpha<=1.0f)) return false;
            if(i && (alpha==-1.0f || alpha==0.0f)) ++hidden;
        }
        count=n;return true;
    }
    bool matches(const unsigned char* bones,unsigned n) const {
        if(!count || n!=count || !bones) return false;
        for(unsigned i=0;i<n;++i) {
            std::uint32_t candidate;std::memcpy(&candidate,bones+72*i,4);
            if(candidate!=key[i]) return false;
        }
        return true;
    }
    bool wasHidden(unsigned index) const {
        // Preserve fully hidden parts only; retain native partial fades.
        return index>0 && index<count &&
               (opacity[index]==0xBF800000u || (opacity[index]&0x7FFFFFFFu)==0);
    }
    float visibility(unsigned index) const {
        float value;
        std::memcpy(&value,&opacity[index],sizeof value);
        return value;
    }
};
// Both retail detail meshes use this palette. Every vertex of every shield
// triangle has its entire weight on pivot 3; no body triangle uses it.
static const unsigned kFlPeacekeeperBones=22, kFlShieldPivot=3;
static const std::uint32_t kFlShieldBoneKey=0xA3E8D6CEu; // hash("shield")
static const std::uint16_t kFlPeacekeeperRemap[]={
    0,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21
};
// Retail enum table: ObjectStatus UNDER_FROZEN = 206, in Object+128's
// seven-word bitset. This is distinct from the generic disable flags at +620.
static const unsigned kFlObjectFrozenOffset=152,kFlObjectFrozenMask=0x4000;
static const unsigned kFlFrozenShaderHashes[13][2]={
    {0xA0D97A14,0xA9C4BAA0},{0x160F89B3,0x48703AC3},{0x8DEB1DDA,0xA9C4BAA0},
    {0x67CCE844,0xA9C4BAA0},{0x0D55A2F6,0xA9C4BAA0},{0xA8972A70,0xAE4AB229},
    {0x69C73793,0xAE4AB229},{0xF0ED0942,0xAE4AB229},{0x20DCA82E,0x08864FFD},
    {0x094EC01D,0xCB25D9B0},{0xE91F815B,0xCB25D9B0},{0x7B54C046,0xCB25D9B0},
    {0,0x8363FF2A}
};
inline bool fl_frozen_peacekeeper(unsigned templateId,unsigned statusWord6,unsigned retailFrozenShader,
                                 bool sameState,bool newGeometry) {
    return templateId==0x139CBC97u && (statusWord6&kFlObjectFrozenMask) && retailFrozenShader && sameState && newGeometry;
}
#endif
