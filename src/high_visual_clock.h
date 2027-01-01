// The >90 scheduler accepts native simulation batches independently of display.
// A model-clock step must therefore follow elapsed display time, not 1/targetFPS.
#ifndef FL_HIGH_VISUAL_CLOCK_H
#define FL_HIGH_VISUAL_CLOCK_H
#include <cstdint>
#include <cstddef>
struct FlHighVisualClock {
    unsigned remainderUs=0;
    std::uint64_t elapsedUs=0, advancedMs=0;
    unsigned step(std::uint64_t frameUs) {
        // Match the high scheduler's bounded step after loading/minimizing.
        if(frameUs>33000) frameUs=33000;
        elapsedUs+=frameUs;
        const unsigned sum=remainderUs+(unsigned)frameUs;
        const unsigned ms=sum/1000;
        remainderUs=sum%1000;advancedMs+=ms;
        return ms;
    }
};

struct FlModelClockEntry {
    std::uintptr_t module=0,drawable=0,geometry=0,state=0;
    std::uint64_t visualMs=0;
    unsigned nativeStamp=0;
};
struct FlModelClockTicket { FlModelClockEntry* entry=nullptr; unsigned delta=0; bool adjust=false; };
struct FlModelVisualClock {
    FlModelClockEntry rows[1024];
    unsigned corrected=0,overflow=0,resets=0,lastNativeDelta=0,lastModelDelta=0;
    FlModelClockTicket begin(std::uintptr_t module,std::uintptr_t drawable,std::uintptr_t geometry,
                            std::uintptr_t state,unsigned nativeLast,unsigned stamp,std::uint64_t now) {
        FlModelClockTicket t;
        const unsigned home=(unsigned)((module>>4)^(drawable>>6))&1023u;
        FlModelClockEntry* empty=nullptr;
        for(unsigned i=0;i<4;++i) {
            auto& e=rows[(home+i)&1023u];
            if(e.module==module && e.drawable==drawable) {t.entry=&e;break;}
            if(!empty && (!e.module || (now>=e.visualMs && now-e.visualMs>33000))) empty=&e;
        }
        if(!t.entry) {
            if(!empty) {++overflow;return t;}
            t.entry=empty;*empty={};
        }
        auto& e=*t.entry;
        const bool known=e.module==module && e.drawable==drawable && e.geometry==geometry && e.state==state &&
            e.nativeStamp==nativeLast && now>=e.visualMs && now-e.visualMs<=1000;
        if(known && stamp!=nativeLast) {
            t.delta=(unsigned)(now-e.visualMs);t.adjust=t.delta!=stamp-nativeLast;
        } else if(!known) ++resets;
        e.module=module;e.drawable=drawable;e.geometry=geometry;e.state=state;e.visualMs=now;e.nativeStamp=nativeLast;
        return t;
    }
    void finish(const FlModelClockTicket& t,unsigned stamp) { if(t.entry) t.entry->nativeStamp=stamp; }
};
#endif
