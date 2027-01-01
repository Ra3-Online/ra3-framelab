// Execute the real shader-rebuild wrapper with owned retail-shaped objects.
// Native render calls are substituted; there is no game, injection or disk IO.
static unsigned char freezeM[660],freezeD[1024],freezeO[1300],freezeT[260];
static unsigned char freezeOld[300],freezeNew[300],freezeOldBones[72*4],freezeNewBones[72*4];
static unsigned freezeShader[4],freezeRules[13][4],freezeOriginalHashes[13];
static void* freezeShaderList[2];
static const char freezeDefaultTechnique[]="Default";
static unsigned freezeNativeCalls,freezeEvalCalls,freezeCopyCalls,freezeOpacityCalls;
static bool freezeReuse=false;
static char freezeResult=0x65;
static int __fastcall owned_freeze_eval(void* p,void*) {
    ++freezeEvalCalls;check(p==freezeOld || p==freezeNew,"freeze evaluates only the two owned render geometries");return 0;
}
static int __fastcall owned_freeze_copy(void* dest,void*,void* src) {
    ++freezeCopyCalls;
    check(dest==freezeNew+168 && src==freezeOld+168,"freeze uses native controller +168 on source and replacement");
    memcpy(dest,src,40);return 0;
}
static void __fastcall owned_freeze_opacity(void* tree,void*,int index,float alpha) {
    ++freezeOpacityCalls;
    check(tree==freezeNew+116 && index==2 && (alpha==0.0f || alpha==-1.0f),
          "freeze forwards the outgoing hidden visibility to the matching bone");
    memcpy(freezeNewBones+index*72+64,&alpha,sizeof alpha);
}
static char __fastcall owned_freeze_rebuild(void* self,void*,void* model,char force,void* state) {
    ++freezeNativeCalls;
    check(self==freezeM && model==(void*)0x100 && state==(void*)0x200 && force==1,
          "freeze forwards original native model/state/force arguments exactly once");
    if(!freezeReuse && freezeResult) {
        InterlockedDecrement((volatile long*)(freezeOld+4));
        put(freezeM,12,(unsigned)freezeNew);
        freezeM[168]=0; // native model disposal clears the animation-pause flag
    }
    return freezeResult;
}
static void reset_freeze_fixture() {
    memset(freezeM,0,sizeof freezeM);memset(freezeD,0,sizeof freezeD);memset(freezeO,0,sizeof freezeO);
    memset(freezeT,0,sizeof freezeT);memset(freezeOld,0,sizeof freezeOld);memset(freezeNew,0,sizeof freezeNew);
    memset(freezeOldBones,0,sizeof freezeOldBones);memset(freezeNewBones,0,sizeof freezeNewBones);
    put(freezeM,8,(unsigned)freezeD);put(freezeM,12,(unsigned)freezeOld);put(freezeM,60,0x100);put(freezeM,64,0x200);
    put(freezeD,4,(unsigned)freezeT);put(freezeD,312,(unsigned)freezeO);
    put(freezeD,580,(unsigned)freezeShaderList);put(freezeD,584,(unsigned)(freezeShaderList+1));
    put(freezeT,8,0x139CBC97);put(freezeO,620,2);put(freezeO,kFlObjectFrozenOffset,kFlObjectFrozenMask);
    freezeShader[0]=0x88776655;freezeShader[1]=7;freezeShader[2]=13;freezeShader[3]=(unsigned)freezeRules;
    freezeShaderList[0]=freezeShader;freezeShaderList[1]=NULL;
    for(unsigned i=0;i<13;++i) {
        freezeOriginalHashes[i]=kFlFrozenShaderHashes[i][0];
        freezeRules[i][0]=freezeOriginalHashes[i] ? (unsigned)&freezeOriginalHashes[i]:0;
        freezeRules[i][1]=kFlFrozenShaderHashes[i][1];freezeRules[i][2]=7;freezeRules[i][3]=(unsigned)freezeDefaultTechnique;
    }
    for(auto geom : {freezeOld,freezeNew}) {put(geom,0,0xC6BD08);put(geom,4,3);}
    put(freezeOld,124,(unsigned)freezeOldBones);put(freezeOld,128,(unsigned)(freezeOldBones+sizeof freezeOldBones));
    put(freezeNew,124,(unsigned)freezeNewBones);put(freezeNew,128,(unsigned)(freezeNewBones+sizeof freezeNewBones));
    for(unsigned i=0;i<4;++i) {
        put(freezeOldBones,i*72,0xAA00+i);put(freezeNewBones,i*72,0xAA00+i);
        put(freezeOldBones,i*72+64,i==2 ? 0:0x3F800000);put(freezeNewBones,i*72+64,0x3F800000);
    }
    put(freezeOld,168,0x12340000);put(freezeOld,176,0x42AEABEF); // fractional frozen pose, not frame zero
    put(freezeOld,180,0x42100000);put(freezeOld,184,0x3E800000);put(freezeOld,188,0);
    freezeReuse=false;freezeResult=0x65;freezeNativeCalls=freezeEvalCalls=freezeCopyCalls=freezeOpacityCalls=0;
    g_freezeFixOn=true;g_freezeProbeOn=false;
    g_wallModelFn=(void*)&owned_freeze_rebuild;g_freezeEvalFn=(void*)&owned_freeze_eval;
    g_freezeCopyFn=(void*)&owned_freeze_copy;g_freezeOpacityFn=(void*)&owned_freeze_opacity;
}
// A separate naked caller avoids MSVC using EBX as an aligned local-frame
// pointer in the C++ test function while this ABI fixture deliberately seeds it.
static unsigned freezeSpBefore,freezeSpAfter,freezeBxAfter,freezeSiAfter,freezeDiAfter,freezeAxAfter,freezeBpBefore,freezeBpAfter;
static unsigned short freezeCwBefore,freezeCwAfter;
static const double freezeCanary=1.234567890123;
static double freezeOut;
static __declspec(naked) void owned_freeze_abi() {
    __asm {
        push ebx
        push esi
        push edi
        mov freezeSpBefore,esp
        mov freezeBpBefore,ebp
        fnstcw freezeCwBefore
        fld freezeCanary
        mov ebx,12345678h
        mov esi,23456789h
        mov edi,3456789Ah
        push 200h
        push 1
        push 100h
        lea ecx,freezeM
        call fl_wrap_frozen_rebuild
        mov freezeSpAfter,esp
        mov freezeBpAfter,ebp
        mov freezeBxAfter,ebx
        mov freezeSiAfter,esi
        mov freezeDiAfter,edi
        mov freezeAxAfter,eax
        fstp qword ptr freezeOut
        fnstcw freezeCwAfter
        pop edi
        pop esi
        pop ebx
        ret
    }
}
static void test_frozen_appearance() {
    auto savedModel=g_wallModelFn,savedEval=g_freezeEvalFn,savedCopy=g_freezeCopyFn,savedOpacity=g_freezeOpacityFn;
    const bool savedFix=g_freezeFixOn,savedProbe=g_freezeProbeOn;
    reset_freeze_fixture();unsigned char beforeO[sizeof freezeO],beforeD[sizeof freezeD];
    memcpy(beforeO,freezeO,sizeof freezeO);memcpy(beforeD,freezeD,sizeof freezeD);
    const char result=fl_wrap_frozen_rebuild(freezeM,NULL,(void*)0x100,1,(void*)0x200);
    check(result==0x65 && freezeNativeCalls==1 && freezeEvalCalls==2 && freezeCopyCalls==1 && freezeOpacityCalls==1,
          "frozen shotgun fixture retains original result, pose and hidden shield across one shader rebuild");
    check(!memcmp(freezeOld+168,freezeNew+168,40) && fl_visual_word(freezeNewBones,2*72+64)==0 &&
          fl_visual_word(freezeNewBones,1*72+64)==0x3F800000 && fl_visual_word(freezeOld,4)==2,
          "native blend/pose is copied without frame reset; visible body remains visible; source reference is balanced");
    check(!memcmp(beforeO,freezeO,sizeof freezeO)&&!memcmp(beforeD,freezeD,sizeof freezeD),
          "freeze appearance repair never writes gameplay status, MC or drawable fields");
    reset_freeze_fixture();put(freezeOldBones,2*72+64,0xBF800000u);
    put(freezeOldBones,72+64,0xBE800000u); // an unrelated in-progress blend
    fl_wrap_frozen_rebuild(freezeM,NULL,(void*)0x100,1,(void*)0x200);
    check(freezeCopyCalls==1 && freezeOpacityCalls==1 && fl_visual_word(freezeNewBones,2*72+64)==0xBF800000u,
          "retail -1 visibility survives the rebuild and fractional signed channels do not reject the pose");
    reset_freeze_fixture();put(freezeOldBones,2*72+64,0xBFC00000u);
    fl_wrap_frozen_rebuild(freezeM,NULL,(void*)0x100,1,(void*)0x200);
    check(freezeCopyCalls==0,"out-of-domain negative visibility refuses pose transfer");
    reset_freeze_fixture();put(freezeOldBones,2*72+64,0x3F800000);
    fl_wrap_frozen_rebuild(freezeM,NULL,(void*)0x100,1,(void*)0x200);
    check(freezeCopyCalls==1 && !freezeOpacityCalls,"riot-shield fixture keeps an already visible shield visible");
    for(unsigned scenario=0;scenario<7;++scenario) {
        reset_freeze_fixture();
        if(scenario==0) put(freezeO,kFlObjectFrozenOffset,0); // thaw; generic disable word may still be 2
        if(scenario==1) put(freezeT,8,0x1111); // different retail unit/MOD
        if(scenario==2) put(freezeD,584,(unsigned)freezeShaderList); // no shader
        if(scenario==3) put(freezeOld,168,0); // no outgoing pose
        if(scenario==4) put(freezeOld,0,0x2222); // unsupported render class
        if(scenario==5) put(freezeNewBones,72,0x3333); // hierarchy changed
        if(scenario==6) freezeReuse=true; // native declined to replace geometry
        fl_wrap_frozen_rebuild(freezeM,NULL,(void*)0x100,1,(void*)0x200);
        check(freezeNativeCalls==1 && !freezeCopyCalls && !freezeOpacityCalls,
              "thaw, unrelated unit, absent shader/pose, unknown class, mismatched topology or reused geometry stays native");
    }
    reset_freeze_fixture();freezeResult=0;
    check(fl_wrap_frozen_rebuild(freezeM,NULL,(void*)0x100,1,(void*)0x200)==0 &&
          freezeNativeCalls==1 && !freezeCopyCalls && fl_visual_word(freezeOld,4)==3,
          "native early return preserves result and releases the temporary source reference");
    reset_freeze_fixture();put(freezeOldBones,64,0x7FC00000);
    fl_wrap_frozen_rebuild(freezeM,NULL,(void*)0x100,1,(void*)0x200);
    check(!freezeCopyCalls && !freezeOpacityCalls,"invalid bone opacity refuses appearance restoration");
    reset_freeze_fixture();put(freezeO,620,0);
    fl_wrap_frozen_rebuild(freezeM,NULL,(void*)0x100,1,(void*)0x200);
    check(freezeCopyCalls==1,"actual UNDER_FROZEN flag qualifies before the later generic animation-disable flag is set");
    reset_freeze_fixture();
    check(fl_retail_frozen_shader(freezeD),"complete owned retail Frozen shader rule profile is recognized");
    for(unsigned i=0;i<13;++i) {
        freezeRules[i][1]^=1;
        check(!fl_retail_frozen_shader(freezeD),"any changed Frozen replacement rule refuses classification");
        freezeRules[i][1]^=1;
    }
    freezeShader[1]=8;check(!fl_retail_frozen_shader(freezeD),"other priority refuses Frozen classification");freezeShader[1]=7;
    freezeShader[2]=14;check(!fl_retail_frozen_shader(freezeD),"other shader rule count refuses before reading unknown memory");freezeShader[2]=13;
    unsigned otherShader[4]={0,7,0,0};freezeShaderList[1]=otherShader;put(freezeD,584,(unsigned)(freezeShaderList+2));
    check(!fl_retail_frozen_shader(freezeD),"later equal-priority foreign shader wins native selection and excludes Frozen repair");
    freezeShaderList[0]=otherShader;freezeShaderList[1]=freezeShader;
    check(fl_retail_frozen_shader(freezeD),"later equal-priority Frozen shader matches native selection");
    reset_freeze_fixture();
    owned_freeze_abi();
    check(freezeSpBefore==freezeSpAfter && freezeCwBefore==freezeCwAfter && freezeCanary==freezeOut &&
          (freezeAxAfter&255)==0x65 && freezeBxAfter==0x12345678 && freezeSiAfter==0x23456789 &&
          freezeDiAfter==0x3456789A && freezeBpBefore==freezeBpAfter,
          "actual x86 frozen rebuild balances ret12 and preserves result, nonvolatile GPRs and live x87 value/control word");
    g_wallModelFn=savedModel;g_freezeEvalFn=savedEval;g_freezeCopyFn=savedCopy;g_freezeOpacityFn=savedOpacity;
    g_freezeFixOn=savedFix;g_freezeProbeOn=savedProbe;
}

static const void* shieldOriginalTree;
static const unsigned short* const* shieldOriginalRemap;
static unsigned char shieldUploaded[72*kFlPeacekeeperBones];
static bool shieldUsedCopy=false;
static unsigned shieldUploadCalls=0;
static int __cdecl owned_skin_upload(const void* tree,const unsigned short* const* remap,int joints) {
    ++shieldUploadCalls;
    shieldUsedCopy=tree!=shieldOriginalTree;
    check(remap==shieldOriginalRemap && joints==2,"skin upload keeps palette remap and joint count");
    memcpy(shieldUploaded,(const void*)(uintptr_t)fl_visual_word(tree,8),sizeof shieldUploaded);
    return 0x2681;
}

static void test_frozen_shield_upload() {
    const auto savedUpload=g_skinUpload;
    const bool savedFix=g_freezeFixOn;
    const auto savedModel=g_wallModelFn,savedEval=g_freezeEvalFn,savedCopy=g_freezeCopyFn,savedOpacity=g_freezeOpacityFn;
    const bool savedProbe=g_freezeProbeOn;
    unsigned short indices[sizeof kFlPeacekeeperRemap/sizeof *kFlPeacekeeperRemap];
    const unsigned short* remap[]={indices,indices+sizeof indices/sizeof *indices};
    unsigned char bones[sizeof shieldUploaded];
    void* drawList[]={freezeM,NULL};
    const unsigned shieldQuat=kFlShieldPivot*72+36;
    g_skinUpload=&owned_skin_upload;
    shieldOriginalTree=freezeNew+116;shieldOriginalRemap=remap;
    enum Case { shotgun, freshBind, shieldMode, pendingShield, thaw, wrongShader, otherUnit,
        staleOwner, staleGeometry, negativeFade, positiveFade, visible, zeroMidSwitch, invalidVisibility, wrongRig, wrongRemap,
        unboundNoTrack, disabled, count };
    for(int scenario=0;scenario<count;++scenario) {
        reset_freeze_fixture();
        memcpy(indices,kFlPeacekeeperRemap,sizeof indices);
        for(unsigned i=0;i<sizeof bones;++i) bones[i]=(unsigned char)(i*37+11);
        put(bones,kFlShieldPivot*72,kFlShieldBoneKey);put(bones,kFlShieldPivot*72+4,(unsigned)bones);
        put(bones,kFlShieldPivot*72+64,0xBF800000u);
        put(freezeT,4,0x942FFF2Du);put(freezeO,244,(unsigned)freezeD);
        put(freezeD,376,(unsigned)drawList);put(freezeM,12,(unsigned)freezeNew);put(freezeM,284,0x1234);
        put(freezeNew,124,(unsigned)bones);put(freezeNew,128,(unsigned)(bones+sizeof bones));
        put(freezeNew,168,0x1234);put(freezeNew,248,(unsigned)(freezeD+608));
        switch(scenario) {
        case freshBind: case unboundNoTrack:
            put(freezeNew,168,0);put(bones,kFlShieldPivot*72+64,0x3F800000);
            if(scenario==unboundNoTrack) put(freezeM,284,0);
            break;
        case shieldMode: put(freezeM,436,1);break;
        case pendingShield: put(freezeO,196,1);break;
        case thaw: put(freezeO,kFlObjectFrozenOffset,0);break;
        case wrongShader: freezeRules[1][1]^=1;break;
        case otherUnit: put(freezeT,8,0x123456);break;
        case staleOwner: put(freezeO,244,0);break;
        case staleGeometry: put(freezeM,12,(unsigned)freezeOld);break;
        case negativeFade: put(bones,kFlShieldPivot*72+64,0xBF000000);break;
        case positiveFade: put(bones,kFlShieldPivot*72+64,0x3E800000);break;
        case invalidVisibility: put(bones,kFlShieldPivot*72+64,0x7FC00000);break;
        case visible: put(bones,kFlShieldPivot*72+64,0x3F800000);break;
        case zeroMidSwitch: put(bones,kFlShieldPivot*72+64,0);break;
        case wrongRig: put(bones,kFlShieldPivot*72,0xBAADF00D);break;
        case wrongRemap: indices[2]=2;break;
        case disabled: g_freezeFixOn=false;break;
        }
        unsigned char before[sizeof bones],expected[sizeof bones];
        memcpy(before,bones,sizeof bones);memcpy(expected,bones,sizeof bones);
        const bool shouldHide=scenario==shotgun || scenario==freshBind || scenario==negativeFade || scenario==zeroMidSwitch;
        if(shouldHide) memset(expected+shieldQuat,0,4*sizeof(float));
        shieldUploadCalls=0;
        const int result=fl_wrap_shield_upload(shieldOriginalTree,remap,2);
        check(result==0x2681 && shieldUploadCalls==1 && shieldUsedCopy==shouldHide,
              "current frozen shotgun and first bind pose use a temporary GPU palette exactly once");
        check(!memcmp(expected,shieldUploaded,sizeof bones) && !memcmp(before,bones,sizeof bones),
              "only the uploaded shield rotation differs; native bones and all body/weapon transforms are intact");
    }
    g_skinUpload=savedUpload;g_freezeFixOn=savedFix;g_freezeProbeOn=savedProbe;
    g_wallModelFn=savedModel;g_freezeEvalFn=savedEval;g_freezeCopyFn=savedCopy;g_freezeOpacityFn=savedOpacity;
}

static void test_high_visual_clock() {
    for(unsigned actual : {30u,60u,90u,120u,135u,165u,240u}) {
        FlHighVisualClock clock;unsigned sum=0;
        // Integer microsecond inputs sum to one second exactly. Display below
        // target must not turn one second of walking into actual/165 seconds.
        for(unsigned i=0;i<actual;++i) sum+=clock.step((i+1)*1000000u/actual-i*1000000u/actual);
        if(actual>=60) check(sum==1000 && clock.remainderUs==0,"HIGH visual clock advances one second at actual display rates below/at/above target");
        else check(sum==990,"long display gaps retain the explicit 33ms per-update recovery bound");
    }
    FlHighVisualClock clock;
    check(clock.step(6001)==6 && clock.step(6001)==6 && clock.step(998)==1 && clock.elapsedUs==13000 && clock.advancedMs==13,
          "visual clock carries submillisecond remainder without target-FPS rounding drift");
    check(clock.step(0)==0 && clock.step(10000000)==33,"zero/backward time adds no step; resume never adds a multi-second animation jump");
    g_highOn=true;g_targetFps=165;g_ratio=11;g_groups=FL_G_CLOCK;g_clockAcc=g_clockWant=0;g_msPerFrame=13;
    unsigned char engine[128]={};fl_hook_perframe(engine);
    check(g_msPerFrame==6 && g_clockAcc==200,"HIGH model correction retains the legacy shared clock used by accepted particle/glow timing");
    g_highOn=false;g_groups=0;
}

static unsigned modelClockSeen=0,modelClockCalls=0;
static bool modelClockDecline=false;
static void __fastcall owned_model_animate(void* self,void*) {
    ++modelClockCalls;modelClockSeen=*g_constructionStamp-fl_visual_word(self,200);
    if(!modelClockDecline) put((unsigned char*)self,200,*g_constructionStamp);
}
static void test_model_local_clock() {
    unsigned char module[700]={},drawable[1024]={},object[1300]={},tpl[300]={};
    put(module,8,(unsigned)drawable);put(module,12,0x1111);put(module,64,0x2222);put(module,284,0x3333);put(module,300,1);
    put(drawable,4,(unsigned)tpl);put(drawable,312,(unsigned)object);
    unsigned stamp=6;auto savedStamp=g_constructionStamp;auto savedAnimate=g_constructionAnimateFn;
    const bool savedHigh=g_highOn,savedConstruction=g_constructionOn,savedProbe=g_freezeProbeOn;
    g_constructionStamp=&stamp;g_constructionAnimateFn=(void*)&owned_model_animate;
    g_highOn=true;g_constructionOn=false;g_freezeProbeOn=false;g_modelVisualClock={};g_highVisualClock={};
    g_highVisualClock.advancedMs=11;modelClockCalls=0;modelClockDecline=false;
    fl_wrap_construction_prepare(module,NULL);
    check(modelClockSeen==6 && fl_visual_word(module,200)==6,"first model observation retains native delta and anchors the visual clock");
    stamp=12;g_highVisualClock.advancedMs=22;
    fl_wrap_construction_prepare(module,NULL);
    check(modelClockSeen==11 && fl_visual_word(module,200)==12 && stamp==12 && g_modelVisualClock.corrected==1,
          "actual prepare corrects slow walking to elapsed display time while preserving the native global/stored stamp");
    stamp=18;g_highVisualClock.advancedMs=33;
    module[520]=1;fl_wrap_construction_prepare(module,NULL);module[520]=0;
    check(modelClockSeen==6 && fl_visual_word(module,200)==18,"native one-shot W3D delta override bypasses model clock seeding");
    stamp=24;g_highVisualClock.advancedMs=44;put(module,64,0x4444);
    fl_wrap_construction_prepare(module,NULL);
    check(modelClockSeen==6 && fl_visual_word(module,200)==24,"animation-state replacement invalidates the model clock anchor");
    stamp=30;g_highVisualClock.advancedMs=55;modelClockDecline=true;
    fl_wrap_construction_prepare(module,NULL);modelClockDecline=false;
    check(modelClockSeen==11 && fl_visual_word(module,200)==24,"declined native animation call restores its original model timestamp");
    stamp=36;g_highVisualClock.advancedMs=66;fl_wrap_construction_prepare(module,NULL);
    check(modelClockSeen==11 && fl_visual_word(module,200)==36 && modelClockCalls==6,
          "next native animation call runs once and exits with the original clock-domain stamp");
    g_highOn=false;stamp=42;g_highVisualClock.advancedMs=80;fl_wrap_construction_prepare(module,NULL);
    check(modelClockSeen==6 && fl_visual_word(module,200)==42,"30/60/90 prepare path retains native delta without HIGH model correction");
    FlModelVisualClock bounded;auto first=bounded.begin(16,32,48,64,0,6,10);bounded.finish(first,6);
    auto changed=bounded.begin(16,32,49,64,6,12,21);
    check(!changed.adjust,"geometry replacement drops cached model timing rather than carrying another pose's history");
    bounded.finish(changed,12);auto longGap=bounded.begin(16,32,49,64,12,100,3000);
    check(!longGap.adjust,"long offscreen/loading gap falls back to native timing instead of a large forced catch-up");
    g_constructionStamp=savedStamp;g_constructionAnimateFn=savedAnimate;
    g_highOn=savedHigh;g_constructionOn=savedConstruction;g_freezeProbeOn=savedProbe;
    g_modelVisualClock={};g_highVisualClock={};
}
