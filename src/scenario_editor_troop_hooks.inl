// troops1227: a troop on land drawn as one of our models (부대 모양). Included by scenario_editor_ship_hooks.inl inside namespace ships, after hook_show; the numbers are in
// scenario_troop_rules.h, the pieces come from scenario_editor_ship_models.inl. The display of a troop (+740h: 0 soldiers, 1 a ship, 2 an engine, 3 전상돌격) has one way to
// show the whole troop as one model, the ship's: such a display is told 1 with our model id, and the few places that take 1 for "on water" are answered here:
//   1CBAF9  once a frame, before the models are asked for: the look is chosen again when the formation of the troop changed, or when no piece was left
//   1CC0D0  the action of the model: a ship only sinks (3) or floats (0); ours gets what the troop does (+60h), as the original's soldiers do. The relay alone, no code of ours.
//   1CC16F  the picture of a sinking ship: not for ours
//   1CDC40, 1CDCC1  the height: a ship never lies under the water (445), a troop on land may (420)
//   1C2EBB  the arrows of an attack: none beside a model that shoots its own
// 전상돌격 (3), a supply troop and a troop on water look as before.
using PiecesFn=unsigned(__fastcall *)(Obj,Obj,int);using GroundFn=float(__fastcall *)(Obj,float,float);using SinkFn=void(__fastcall *)(Obj,unsigned,Obj,float,Obj,int);
static PiecesFn next_pieces;static GroundFn next_ground;static NowFn next_height,next_arrows;static SinkFn next_sink;static void *next_action;static volatile LONG shaped;
static thread_local float ground_now;
static bool troop_looks();   // the hooks without which no shape is shown
static unsigned shape_of(const sedit::World &w,Obj army) {   // the shape its formation has now, 0 = the original's soldiers
    if(!army || !w.root || army[sedit::ArmyKindAt]==sedit::ArmyKindSupply)return 0;
    const unsigned place=army[sedit::ArmyLandAt];return sedit::land_place(place)?sedit::form_shape(sedit::form_rules(),army_form(w,army,place)):0u;
}
static bool our_look(Obj display) {return display && sedit::shows_shape(dword(display,sedit::DisplayState),dword(display,sedit::DisplayModel));}
#ifndef NO_RUNTIME_LOG
// edui1227-46: is a look chosen by the thread that draws the troops (1CB940, once a frame)? The first records of a game all come while it loads, before anything is drawn, so they
// say nothing: only a choice within two seconds of a drawn frame counts. scenario_editor_look_apart (its thread, the drawing one), scenario_editor_look_same (how many were the same).
static volatile LONG drawn_by,drawn_at,look_same,look_apart;static thread_local bool looking;
static void look_loads() {InterlockedExchange(&drawn_by,0);}   // edui1228-25: a save or a new game makes every troop on the thread that loads, as the original does: from the next drawn frame on it counts again
static void note_frame() {InterlockedExchange(&drawn_by,static_cast<LONG>(GetCurrentThreadId()));InterlockedExchange(&drawn_at,static_cast<LONG>(GetTickCount()));}
static void note_choice() {   // not our own look_again: that one is on the drawing thread by itself
    if(looking || !drawn_by || GetTickCount()-static_cast<DWORD>(drawn_at)>2000)return;
    const DWORD me=GetCurrentThreadId(),by=static_cast<DWORD>(drawn_by);
    if(me!=by) {if(InterlockedIncrement(&look_apart)<=40)editor_log("scenario_editor_look_apart",me,by);return;}
    const LONG n=InterlockedIncrement(&look_same);if(n==1 || n==10 || n==100 || n==1000)editor_log("scenario_editor_look_same",static_cast<unsigned>(n));
}
#endif
static bool show_shape(Obj display,int state) {   // 1CA4F0 -> 1C9F70 for a display on land: true = it shows our model
    if((state!=0 && state!=2) || !on() || !display || !troop_looks())return false;
    const unsigned shape=shape_of(game_world(),pointer(display,0x40));if(!ship_models::shape_ready(shape) || ship_models::shape_dry(shape))return false;
    next_show(display,1);dword(display,0x830)=1;dword(display,0x838)=0;dword(display,sedit::DisplayModel)=sedit::troop_model(shape);
#ifndef NO_RUNTIME_LOG
    note_choice();
#endif
    const LONG n=InterlockedIncrement(&shaped);if(n<=12)editor_log("scenario_editor_troop_shown",shape,static_cast<unsigned>(n));
    return true;
}
static unsigned pieces_held(Obj display) {   // how many models its list has (1CA380 counts them so)
    const uint32_t *list=reinterpret_cast<const uint32_t *>(pointer(display,sedit::DisplayPieces+0x10));Obj counts=pointer(image,GA(GA_27D4158));
    return counts?dword(counts,(list?*list:81920u)*8ull):1u;
}
static unsigned __fastcall look_again(Obj list,Obj context,int visible) {
#ifndef NO_RUNTIME_LOG
    note_frame();
#endif
    Obj display=list-0x750;const uint32_t state=dword(display,sedit::DisplayState);const bool ours=our_look(display);
    if(!dword(display,0x748) && (ours || (visible && on() && (state==0 || state==2)))) {   // +748h: it is falling, and keeps its look to the end
        const unsigned now=ours?sedit::model_shape(dword(display,sedit::DisplayModel)):0u;
        bool again=ours && ship_models::shape_dry(now) && !pieces_held(display);
        if(!again && ((GetTickCount()+static_cast<unsigned>(reinterpret_cast<uintptr_t>(display)>>4))*0x9E3779B1u)>>29==0) {   // one frame in eight for each, by a hash: a slot of the clock can keep step with the frames and never come
            const unsigned want=on()?shape_of(game_world(),pointer(display,0x40)):0u;
            again=want!=now && (now || (ship_models::shape_ready(want) && !ship_models::shape_dry(want) && troop_looks()));   // ours goes at once, also to a shape that cannot be shown
        }
#ifndef NO_RUNTIME_LOG
        looking=again;
#endif
        if(again)fn<void(__fastcall *)(Obj)>(GA_1CA4F0)(display);
#ifndef NO_RUNTIME_LOG
        looking=false;
#endif
    }
    return next_pieces(list,context,visible);
}
static float __fastcall hook_ground(Obj land,float x,float z) {return ground_now=next_ground(land,x,z);}
static unsigned __fastcall hook_height(Obj army,int,Obj display) {   // the answer is not read here; +14h was written just before
    if(our_look(display))sedit::field<float>(display,sedit::DisplayHeight)=std::max(ground_now,sedit::LandFloor);
    return next_height(army);
}
static void __fastcall hook_sink(Obj effects,unsigned kind,Obj at,float size,Obj display,int last) {if(!our_look(display))next_sink(effects,kind,at,size,display,last);}
static unsigned __fastcall hook_arrows(Obj army,int,Obj display) {return our_look(display) && sedit::troop_row(sedit::model_shape(dword(display,sedit::DisplayModel))).shoots?8u:next_arrows(army);}
static Obj write_action(Obj at) {   // [rsp+30h] is the sixth word handed to 1CFCA0, rsi the display (1CC0D0)
    Obj p=at;const auto put=[&](std::initializer_list<uint8_t> b) {for(const uint8_t x:b)*p++=x;};
    put({0x81,0xBE,0x34,0x08,0,0,static_cast<uint8_t>(sedit::TroopModelFirst),0,0,0, 0x72,28});   // cmp dword [rsi+834h],65h; jb out
    put({0x83,0xBE,0x40,0x07,0,0,1, 0x75,19});                                                    // cmp dword [rsi+740h],1; jne out
    put({0x83,0x7C,0x24,0x30,3, 0x74,12});                                                        // cmp dword [rsp+30h],3; je out: it falls
    put({0x8B,0x46,0x60, 0x83,0xF8,2, 0x77,4, 0x89,0x44,0x24,0x30});                              // mov eax,[rsi+60h]; cmp eax,2; ja out; mov [rsp+30h],eax
    void *const cell=&next_action;put({0x48,0xB8});memcpy(p,&cell,8);p+=8;put({0xFF,0x20});return at;   // out: mov rax,&next_action; jmp [rax]
}
