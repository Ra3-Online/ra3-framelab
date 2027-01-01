static void test_freeze_observer() {
    unsigned char module[660]={},drawable[1024]={},object[1300]={},geometry[300]={},engine[128]={};
    unsigned shader[2]={0x563BBFD0,7};void* list[1]={shader};
    auto ptr=[](unsigned char* b,unsigned off,const void* p){memcpy(b+off,&p,4);};
    ptr(module,8,drawable);ptr(module,12,geometry);ptr(drawable,312,object);
    ptr(drawable,580,list);ptr(drawable,584,list+1);
    put(module,60,0x100);put(module,64,0x200);put(module,284,0xABCDEF01);put(module,300,2);
    put(geometry,168,0xABCDEF01);put(geometry,176,0x41500000);put(geometry,188,0);
    put(object,620,0x2000);module[168]=1;
    unsigned stamp=1234;unsigned char* enginePtr=engine;
    auto oldStamp=g_constructionStamp;auto oldEngine=g_constructionEngineSlot;
    g_constructionStamp=&stamp;g_constructionEngineSlot=&enginePtr;fl_freeze_reset(g_freezeProbe);g_freezeProbeOn=true;
    unsigned char beforeM[sizeof module],beforeD[sizeof drawable],beforeO[sizeof object],beforeG[sizeof geometry];
    memcpy(beforeM,module,sizeof module);memcpy(beforeD,drawable,sizeof drawable);
    memcpy(beforeO,object,sizeof object);memcpy(beforeG,geometry,sizeof geometry);
    fl_observe_frozen_model(module,1);fl_observe_frozen_model(module,2);
    FlFreezeRecord rows[FlFreezeProbe::capacity];unsigned cursor=0,lost=0;
    unsigned count=fl_freeze_copy(g_freezeProbe,cursor,rows,FlFreezeProbe::capacity,lost);
    check(count==2 && rows[0].sample.shaderKey==0x563BBFD0 && rows[0].sample.renderClip==0xABCDEF01 &&
          rows[0].sample.renderFrame==0x41500000 && rows[1].sample.stage==2,
          "freeze observer records real owned shader and render binding fields on both sides of native update");
    check(!memcmp(beforeM,module,sizeof module)&&!memcmp(beforeD,drawable,sizeof drawable)&&
          !memcmp(beforeO,object,sizeof object)&&!memcmp(beforeG,geometry,sizeof geometry),
          "freeze observations do not write model, drawable, object or geometry");
    const bool savedConstruction=g_constructionOn,savedHigh=g_highOn;
    g_constructionOn=false;g_highOn=false;put(module,200,stamp);
    void* moduleArg=module;static const double canary=1.234567890123;
    double output=0;unsigned espBefore=0,espAfter=0,esiAfter=0;
    unsigned short cwBefore=0,cwAfter=0;
    __asm {
        mov espBefore,esp
        fnstcw cwBefore
        fld canary
        mov ecx,moduleArg
        xor edx,edx
        mov esi,12345678h
        call fl_wrap_construction_prepare
        mov esiAfter,esi
        fstp qword ptr output
        fnstcw cwAfter
        mov espAfter,esp
    }
    check(espBefore==espAfter && cwBefore==cwAfter && canary==output && esiAfter==0x12345678,
          "enabled diagnostic inside actual prepare preserves live x87 input, stack and nonvolatile register");
    g_constructionOn=savedConstruction;g_highOn=savedHigh;
    // The wrapper added two early samples; drain them before the bounded burst check.
    fl_freeze_copy(g_freezeProbe,cursor,rows,FlFreezeProbe::capacity,lost);
    for(unsigned i=0;i<30;++i) fl_observe_frozen_model(module,2);
    count=fl_freeze_copy(g_freezeProbe,cursor,rows,FlFreezeProbe::capacity,lost);
    check(count==4,"unchanged frozen state stops tracing after the bounded early sample burst");
    stamp+=1000;fl_observe_frozen_model(module,1);
    count=fl_freeze_copy(g_freezeProbe,cursor,rows,FlFreezeProbe::capacity,lost);
    check(count==1 && (rows[0].reason&8),"long freeze retains one periodic CPU observation");
    module[168]=0;ptr(drawable,584,list);fl_observe_frozen_model(module,2);
    count=fl_freeze_copy(g_freezeProbe,cursor,rows,FlFreezeProbe::capacity,lost);
    check(count==1 && (rows[0].reason&16),"thaw/removal is recorded before diagnostic cache slot is released");
    fl_observe_frozen_model(module,2);
    check(fl_freeze_copy(g_freezeProbe,cursor,rows,FlFreezeProbe::capacity,lost)==0,
          "ordinary models do not fill the freeze history or consume slots");
    put(drawable,580,0xFFFFFFFC);put(drawable,584,4);fl_observe_frozen_model(module,1);
    count=fl_freeze_copy(g_freezeProbe,cursor,rows,FlFreezeProbe::capacity,lost);
    check(count==1 && rows[0].sample.shaderInvalid==1,"invalid override bounds are reported without dereferencing them");
    FlFreezeSample sample=rows[0].sample;sample.shaderCount=1;sample.shaderInvalid=0;
    AcquireSRWLockShared(&g_freezeProbe.lock);
    const LONG prior=g_freezeProbe.contention;
    fl_freeze_observe(g_freezeProbe,sample);
    ReleaseSRWLockShared(&g_freezeProbe.lock);
    check(g_freezeProbe.contention==prior+1,"renderer drops a diagnostic sample instead of blocking on a report reader");
    fl_freeze_reset(g_freezeProbe);cursor=lost=0;
    check(!g_freezeProbe.written && !g_freezeProbe.contention && !g_freezeProbe.overflow &&
          !g_freezeProbe.rows[0].serial && !fl_freeze_tracked(g_freezeProbe,sample.module,sample.drawable),
          "in-place reset clears history, tracked models and counters and preserves a usable lock");
    for(unsigned i=0;i<300;++i) {sample.status[0]=i;fl_freeze_observe(g_freezeProbe,sample);}
    count=fl_freeze_copy(g_freezeProbe,cursor,rows,FlFreezeProbe::capacity,lost);
    check(count==256 && lost==44 && rows[0].serial==45 && rows[255].serial==300,
          "ring retains latest transitions in order and reports exact unread loss");
    fl_freeze_reset(g_freezeProbe);sample.drawable=16;sample.shaderCount=1;sample.frozen=1;
    for(unsigned i=0;i<5;++i) {sample.module=16*(i*128+1);fl_freeze_observe(g_freezeProbe,sample);}
    check(g_freezeProbe.overflow==1,"bounded hash collisions are explicit and never alter an engine model");
    g_freezeProbeOn=false;g_constructionStamp=oldStamp;g_constructionEngineSlot=oldEngine;fl_freeze_reset(g_freezeProbe);
}
