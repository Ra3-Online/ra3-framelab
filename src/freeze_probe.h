#pragma once

// Bounded CPU-side observations, never an animation or gameplay correction.
// Pointer values are correlation keys only; no retained engine references.
#include <windows.h>
#include <cstdint>
#include <cstring>

struct FlFreezeSample {
    unsigned module, drawable, object, geometry, modelState, animationState;
    unsigned stamp, lastStamp, phase, status[2], frozen, restart, stage;
    unsigned shaderCount, shaderKey, shaderInvalid, renderClip, renderFrame, renderMode;
    unsigned clip[3], mode[3], current[3], previous[3], mc[15];
};
struct FlFreezeRecord { unsigned serial, reason; FlFreezeSample sample; };
struct FlFreezeEntry { bool used; unsigned savedStamp, early; FlFreezeSample sample; };
struct FlFreezeProbe {
    enum { capacity=256, entries=128 };
    SRWLOCK lock;
    FlFreezeRecord rows[capacity];
    FlFreezeEntry table[entries];
    unsigned written, overflow;
    volatile LONG contention;
};
// Called only while the observer is quiescent. Keep its initialized SRW lock.
// Reset the storage in place: assigning a large aggregate temporary triggered
// MSVC 14.52 x86 C1001 in both the observer fixture and the install path.
inline void fl_freeze_reset(FlFreezeProbe& p) {
    std::memset(p.rows, 0, sizeof p.rows);
    std::memset(p.table, 0, sizeof p.table);
    p.written = p.overflow = 0;
    p.contention = 0;
}
inline bool fl_freeze_tracked(FlFreezeProbe& p,unsigned module,unsigned drawable) {
    if(!TryAcquireSRWLockShared(&p.lock)) {InterlockedIncrement(&p.contention);return false;}
    const unsigned home=((module>>4)^(drawable>>4))&(FlFreezeProbe::entries-1);
    bool found=false;
    for(unsigned i=0;i<4;++i) {
        const FlFreezeEntry& e=p.table[(home+i)&(FlFreezeProbe::entries-1)];
        if(e.used && e.sample.module==module && e.sample.drawable==drawable) {found=true;break;}
    }
    ReleaseSRWLockShared(&p.lock);return found;
}
inline bool fl_freeze_changed(const FlFreezeSample& a,const FlFreezeSample& b) {
    return a.object!=b.object || a.geometry!=b.geometry || a.modelState!=b.modelState ||
        a.animationState!=b.animationState || a.frozen!=b.frozen || a.shaderKey!=b.shaderKey ||
        a.shaderCount!=b.shaderCount || a.shaderInvalid!=b.shaderInvalid ||
        memcmp(a.status,b.status,sizeof a.status) || memcmp(a.clip,b.clip,sizeof a.clip) ||
        memcmp(a.mc,b.mc,sizeof a.mc);
}
inline void fl_freeze_observe(FlFreezeProbe& p,const FlFreezeSample& s) {
    if(!TryAcquireSRWLockExclusive(&p.lock)) {InterlockedIncrement(&p.contention);return;}
    const unsigned home=((s.module>>4)^(s.drawable>>4))&(FlFreezeProbe::entries-1);
    FlFreezeEntry* slot=NULL; FlFreezeEntry* empty=NULL;
    for(unsigned i=0;i<4;++i) {
        FlFreezeEntry& e=p.table[(home+i)&(FlFreezeProbe::entries-1)];
        if(!e.used) {if(!empty) empty=&e;}
        else if(e.sample.module==s.module && e.sample.drawable==s.drawable) {slot=&e;break;}
    }
    const bool interesting=s.frozen || s.shaderCount || s.shaderInvalid;
    unsigned reason=0;
    if(!slot && interesting) {
        slot=empty;
        if(slot) {*slot={};slot->used=true;reason=1;}
        else ++p.overflow;
    }
    if(slot) {
        if(!reason && fl_freeze_changed(slot->sample,s)) reason|=2;
        if(slot->early<8) {++slot->early;reason|=4;}
        if((unsigned)(s.stamp-slot->savedStamp)>=1000) reason|=8;
        if(!interesting) reason|=16;
        if(reason) {
            const unsigned serial=++p.written;
            p.rows[(serial-1)&(FlFreezeProbe::capacity-1)]={serial,reason,s};
            slot->savedStamp=s.stamp;
        }
        slot->sample=s;
        if(!interesting) slot->used=false;
    }
    ReleaseSRWLockExclusive(&p.lock);
}

// Called outside render hooks. Copy once under a shared lock; format/write later.
inline unsigned fl_freeze_copy(FlFreezeProbe& p,unsigned& cursor,FlFreezeRecord* out,
                               unsigned cap,unsigned& lost) {
    AcquireSRWLockShared(&p.lock);
    unsigned start=cursor;
    if(p.written-start>FlFreezeProbe::capacity) {
        lost+=p.written-start-FlFreezeProbe::capacity;
        start=p.written-FlFreezeProbe::capacity;
    }
    unsigned copied=0;
    while(start!=p.written && copied<cap) {
        out[copied++]=p.rows[start&(FlFreezeProbe::capacity-1)];++start;
    }
    cursor=start;
    ReleaseSRWLockShared(&p.lock);
    return copied;
}
