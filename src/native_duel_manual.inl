// [extensions] duel_relay (local298-308 [diagnostics] duel_manual_test): the San11-style relay duel (user 2026-11-22 「의용병무리는 일기토에서 아예빼버려 … 버튼이 좌하단에 떠야하고
// 버튼식이어야해 다중일기토는 결국없앨거야 삼11식 릴레이 일기토를 구현할거야 … 일기토합류는 2헥스로 하자 … 플레이어조작에따라 달라져야지」,
// 「한번에 다하고 테세1-4에따라서 유불리가 다르다던데?」; design docs/MANUAL_DUEL.md sections 10-11). Every build since v16.7 (a gameplay-tab test feature; local298-308 diagnostic builds only), inside the duel_multi
// module (installed when this key is on; its hooks dispatch here; the multi-duel feature itself was removed 2026-11-22). A player duel scene whose original block
// has no 일격 is decided by the San11 rules engine (duel_s11_rules.h), one round (합) at a time (local305; local295-304 five at a time):
//   opening: the original intro, charge and clash, once. From the scene decision on the block +0x60 is a neutral one (start HP in
//     every HP column, round codes 0, W/L 2/2), so the clash and the round-1 setup show the start HP.
//   hold (before every 합, from the first frame of state 0xB round 1): the timer +0x4B0 goes back to 0 after every tick (no swing, no HP
//     step, no round end). local295 (user 「대기장면에서 … 지형이 멈춰있어서 정적인 느낌이 되게 별로임」, 「사진2의 두번째 샷이 대기장면으로 더
//     보기 좋았음」): both duelists keep action 0x15 (the gallop of that shot, 37D930 does not move it) and the mod moves them as one
//     pair (hold_ride). local298 (user 「그5 합만 자동」 plan, rehearsal artifact): on a circle (kCircleR 1400, the centre on the camera
//     side, the original riding speed) from the first hold frame, the duelists kSeatGap apart with the enemy easing to kLead ahead,
//     the player's duelist nearest the camera (seated on the far side: both turn around where they stand at that cut; local307: the
//     original seats kept, no lead, a gap straight on, the camera on the player's side instead — see kRideSpeed). The camera
//     is ours (vt+0x68 eye, vt+0x70 rotation): kCamAzim off the travel towards the player's side, kCamPitch down, the riders aimed
//     at the middle of the free screen rectangle, height from the ground (BAAF50) every frame, the eye never under its ground +
//     kEyeClear. local300 (user 「원작의 1.8배만 멀어지게 해줘」, 「원형으로 돌게하면서 실제로 움직이게 바꿔준다며」): the rotation is
//     written absolute (Rot(q) z = forward, Rot(q) y = up: local299 read four writes back exactly so; the original camera's getter
//     rotation is not its view, so nothing is built on it), the distance is 1.8 x the original camera's eye-to-pair distance at the
//     scene's first hold, and the ride never waits on our camera: the hold's first write is read back in the same tick, and a
//     rotation read back off (no rotation writes for the run), an eye not taken, no ground or a fault give the follow camera (the
//     original rotation, the eye 1.8 x back along it from the riding pair); a follow camera that loses the pair sends it home to
//     gallop in place (duel_manual_dist / side / cam / camf / camg / ride).
//   flow (local305, user 2026-11-23 「대기화면은 일기토 처음 시작하고나서 나오고 난입할때나오고 교체버튼 누를때나오고 필살버튼 누를때
//     나오는거야. 5합씩 멈추는게 아니라 … 1합을 2초정도 진행하면서 천천히 진행되는데 플레이어가 실시간으로 태세를 바꾸는거지 필살버튼도
//     실시간으로 누르고 … 선택 안되면 그전 입력이 들어가고 … 교체는 1회로 제한하자」, confirmed 「1A 2C 3A」): every hold plays one 합
//     at its end. A gap hold (camera kGapDist) lasts the installer's gap (local308 duel_relay_gap, kGapMs without it) and needs no click; a full hold (camera kHoldDist, 「확정」) comes at the
//     duel's start, for a 필살 or 교대 pressed (at once in a gap, else after the 합 on stage) and right before a 합 with a join: the
//     next 합 is looked ahead on a copy of the engine (exact for a stance or a 교대, duel_manual_script flow_peeks; 자동 and 필살 are not
//     looked ahead), and a join seats the joiner with its 「난입!」 sticker first. That 합 keeps the command class looked ahead with (a
//     stance changed in the join hold applies; a 필살 or 교대 picked there waits for the 합 after). A full hold with no click for kAutoMs
//     plays the stance (the pick dropped), kHoldCapMs plays the pick. Both sides switch once a duel (Config::swap_limit; joins do not
//     count, a 교대 dropped for a join spends nothing); non-special damage is San11's (dmg 1/1).
//   retreat and criticals (local306, user 「크리티컬이나 자동발동견수 퇴각(교대 횟수 다쓰면 퇴각으로 변하기)는 삼11 코드로 확인해서
//     넣으면안돼?」, confirmed 「1B 2A 3A 4A」): San11's retreat (action 3, 투지 100) is open to both sides (Config::retreat; the
//     computer's kind 15 and a side on 자동 too). The 교대 place reads 퇴각 while no 교대 can be made; pressed it opens the 퇴각 hold
//     (퇴각 picked, 「확정」). The retreat 합 ends the duel, the retreating side loses; a retreating fighter with at least the other's HP
//     gives up the difference + 1 as the other's parting hit (engine retreat_end: San14 settles on end HP; never below 1, so no death
//     or capture). The stances' criticals already in the engine (0x509480: 연속 공격, 자동 견수 = 보호, 투지 +100) and a retreat show as
//     stickers on their side's half; a status line under the strip shows the charge and both guard timers.
//   input (local305 strip): a bottom-left strip up from the first hold to the scene end (owner duel_multi, no frame; drawn by
//     native_duel_digits.inl over this button window as its click catcher; the plain buttons when the overlay draws nothing): the four
//     stances (kept for every 합 until changed), 필살 (on while the engine allows one now), 교대 (on while the side's switch is left and a
//     member who fought waits; 「교대 사용함」 after it), 자동 (the engine plays the side 합 after 합, until turned off or a stance / 필살 /
//     교대 is pressed). A full hold adds its list over the strip (필살기 / 급소 / 무쌍 / 기합 / 견수, or the 교대 members) and 「확정」.
//     Input during a gap applies to the 합 at its end, during a 합 to the 합 after. A click reaches us through the native button callback
//     or by polling the mouse; hidden and disabled buttons take no click. The 투지 is a yellow bar under each HP bar (the 필살 picked or
//     pending in red) and the round number over the medallion is ours (1-30), both drawn on Present too.
//   release: the pair goes back to its hold-start heading and seat offsets about its middle on that frame (the round's own camera takes
//     over), then 374E00(kind of round 1) plays the 합 there; the round states re-centre on the seats (377350 / 377E60 / 377930 all
//     recompute +0x5D0 every frame).
//   specials (local295, 「3. 4 둘다 A」): 급소 plays as 반격 (code 3, state 0xE), 견수 as 막음 on its side, 무쌍 as two or three 회심 scenes in
//     a row (the round end replays state 0xD with the next HP step; the last step is the engine's HP), 기합 shows by its sticker and
//     caption only (local295-310 tried the unused action 0x14 on its duelist; local311 dropped it: the shouter stopped
//     mid-charge). Every special and every join shows a caption (Layout text, 「장비 난입!」 / 「관우 무쌍!」).
//   round end hook (the 37D1C0 calls): a join or swap of the engine is shown as its 합 starts (duel_multi swap_in: model, look, person;
//     the HUD name and face; seat HP and the block's HP before the 합 = the incoming fighter's; a joiner the join hold seated keeps its
//     seat and leaves its sticker out). After the 합 either the duel ended (the original end runs) or the next hold block goes in with
//     pages 3 -> 4 and state 9 (the original round-1 setup: stand, re-seat behind the state-10 camera cut at the same place every time,
//     so the gap rides never drift; state 0xB, the next hold).
//   end: the last block carries the original result of the final pair. 3747A0 is called once with the final pair in the arg rows,
//     both from their duel-start +0xF1, its damage columns forced to the engine's final HP and no 일격 roll (duel_multi's damage and
//     일격 hooks), so the original writes W/L, outcome [0], fate [3] and both +0xF1. A member who fought and was swapped out gets
//     the engine HP in +0xF1 through a forced draw. 37AA90 and the 378890 records go to the final pair (duel_multi apply_hook /
//     record_hook). A skip (state 0x11 before the engine finished): the computer plays the rest at once, the final pair is seated and
//     state 0x11 starts again so 378DD0 reads the final block. A failed settlement check: the original block and every +0xF1 come back.
//   extras: duel_multi's extras of a relay scene are picked within 2 hexes (0-2 per side, band armies excluded), stay under the
//     ground until the engine brings them in, then ride in from behind beside their duelist with the waiting bars.
#include "duel_manual_script.h"
#include "duel_s11_rules.h"
namespace duel_manual {
namespace dm=duel_multi;
namespace sc=duel_manual_script;
namespace s11=duel_s11;
static const int kBlockRounds=5,kMembers=3;   // kBlockRounds: the block's round columns (local305 plays one 합 a block)
static const unsigned kAutoMs=60000,kHoldCapMs=300000,kStateLogs=400,kClickGapMs=250,kRebuilds=6,kCaptionMs=2500,kCaptionTries=3,kEndCaptionMs=4000;
static const unsigned kProbe[6]={1,30,60,120,300,600};
// hold ride (local298, the rehearsal's numbers): the original riding speed (37D930: 20 * 60 / fps a frame); a full hold on a circle of
// kCircleR, the seat headings easing to the pair's over kLeadEase seconds. local307 (user 「아군 무장이랑 적무장 달리는게 살짝
// 어긋나있어서 … 처음부터 일기토 하는 무장들은 같은 양옆에서 달리도록 못하나? 원으로 돌아도 각속도를 똑같이하면 같은 라인에서 달릴텐데」,
// confirmed A): the duelists keep the original seats (local298-306 eased the enemy kLead 250 ahead and turned the pair around), a gap
// rides straight on (the 합's own line: the original rides the round side by side at the same speed, local286), our side camera sits
// on the player's side (cam_side) instead of turning the pair.
static const float kRideSpeed=1200.0f,kCircleR=1400.0f,kLeadEase=1.0f,kSameHeading=0.5f,kPi=3.14159265f;
static const unsigned kSeatLogs=40;
// local307 (user 「A 뒤에서 출발」): a gap starts behind the original seats by the ride left (at most kRideSpeed * kGapMs, placed at the
// camera decision: gap_start) and rides straight into them; a miss up to kArriveSnap at the release is closed there
static const float kArriveSnap=400.0f;
// side camera: kCamAzim off the travel towards the camera side, kCamPitch down, the eye never closer than kEyeClear over its ground,
// the riders' boxes aimed at the middle of the free screen rectangle (gauge, waiting bars, command window and skip buttons left out);
// the distance is duel_manual_script.h hold_distance (local303: fixed kHoldDist 2500, nothing else changes it). kChest: the
// height over a seat the distances are measured to. The follow camera stops the ride after kFollowOff frames with the pair's middle
// outside kFollowEdge of the screen.
static const float kCamAzim=74.0f*kPi/180.0f,kCamPitch=13.0f*kPi/180.0f,kEyeClear=200.0f,kChest=150.0f,kFollowEdge=0.92f;
static const unsigned kFollowOff=20;
enum HoldCam:unsigned {kModeNone=0,kModeSide=1,kModeFollow=2,kModeStill=3};
static const float kRectLeft=500.0f,kRectRight=1860.0f,kRectTop=215.0f,kRectTopBars=300.0f,kRectBottom=1045.0f,kRectSlack=160.0f;
// checks: a written rotation reads back right when forward / up agree this well; the block is the getter's camera within kEyeSame and
// took our eye within kEyeApplied; kQuatTries hold frames to find a block of the original camera
static const float kQuatFwd=0.995f,kQuatUp=0.98f,kEyeSame=5.0f,kEyeApplied=20.0f;
static const unsigned kQuatTries=10;
static const int kActStill=0x15;
// the plain button window (the overlay off): two text rows, the list (three rows of two), the strip (four rows of two)
static const int kColW=200,kGap=6,kTextH=30,kBtnH=44,kPaneW=2*kColW+kGap;
static const int kListTop=2*kTextH+kGap,kStripTop=kListTop+3*(kBtnH+kGap),kPaneH=kStripTop+5*(kBtnH+kGap)-kGap,kPaneX=16,kPaneY=1080-16-kPaneH,kImageId=0x2BA;
static const int kCapW=640,kCapH=40,kCapX=(1920-kCapW)/2,kCapY=236;
// own round number: the gauge's round markers 0x1B-0x1F (827D70 shows the current round's) and its digit nodes 0x36 / 0x37 (827D70
// sets 07_num_(n-1) / 07_num_n on them through 931AB0; local299, the local298 screen showed the original digit), the medallion's
// nodes logged once a scene, the node whose centre places the number, the box it must fall in (1920 x 1080), the fixed place otherwise
static const int kDigitCount=7,kDigitNodes[kDigitCount]={0x1B,0x1C,0x1D,0x1E,0x1F,0x36,0x37},kNumberNode=0x1B;
static const int kMedalNodes[12]={0x1B,0x1C,0x1D,0x1E,0x1F,0x35,0x36,0x37,0x38,0x39,0x3A,0x3B};
static const float kNumberX=960.0f,kNumberY=105.0f,kNumberBox[4]={760.0f,20.0f,1160.0f,220.0f};
// 투지 bars: under the HP bar frames (left 0x17, right 0x31; local288 rects as the fallback), kBarGap below them, kBarH high
static const int kHpFrame[2]={0x17,0x31},kHpFrameAt[2][4]={{390,92,484,20},{1046,92,484,20}},kBarGap=2,kBarH=8;
static const unsigned kNodePos=GA(GA_92F050);
struct Desc {int type,x,y,w,h,r14,id,r1c;const wchar_t *text;int minus1,r2c;};
static_assert(sizeof(Desc)==0x30,"descriptor entry is 0x30 bytes");
// nodes (local305; rps 2026-12-11 six actions): two text cells, the strip (six actions, 필살, 교대, 자동, 「확정」: duel_digits strip_rect order), the list's six
// places (list_rect order: duel_digits kListSpc for the 필살 list, the members on places 0-1 for the 교대 list, 「돌아가기」 on 5)
enum Node:int {NInfo=0,NGauge,NSt0,NSpcBtn=NSt0+sc::kActs,NSwapBtn,NAutoBtn,NOk,NList,NCount=NList+6};
static_assert(NCount<=31,"one native click bit per node");
static_assert(NOk-NSt0==8 && duel_digits::kStripPlaces==9,"the strip has nine places");
static const wchar_t *const kCmdName[sc::kPlanCommands]={L"공격중시",L"방어중시",L"투지중시",L"일발중시",L"필살기",L"기합",L"견수",L"급소",L"무쌍",L"교대",L"퇴각",
                                                          L"빠른 공격",L"강한 공격",L"수비",L"반격",L"기세",L"-"};
static const wchar_t *act_name(int a) {return a>=0 && a<sc::kActs?kCmdName[sc::kCmdAct0+a]:L"-";}
static const wchar_t *const kActionName[6]={L"필살기",L"기합",L"견수",L"퇴각",L"급소",L"무쌍"};   // by engine action (3 퇴각: local306)
static const int kActionSticker[6]={duel_digits::SSpecial,duel_digits::SKiai,duel_digits::SGuard,duel_digits::SRetreat,duel_digits::SCrit,duel_digits::SMusou};   // local303 / 306
// local306: the critical moves of the attacking side (engine SideResult::move 5 / 6 / 7: San11 0x509480) as stickers and captions
static const wchar_t *const kMoveName[3]={L"연속 공격",L"자동 견수",L"투지 상승"};
static const int kMoveSticker[3]={duel_digits::SCombo,duel_digits::SAutoGuard,duel_digits::SSpirit};

struct Round {s11::RoundResult r;int hp[2][kMembers],hp_in[2];};   // hp: every member after the round; hp_in: the fighter before it
struct Combo {int side,n,i,seq[4];};   // 무쌍 in a round: receiver side, hits, hits played, HP steps (seq[n] = the engine's HP)

alignas(16) static int orig[sc::kInts];
alignas(16) static int blk[sc::kInts];           // the block on stage (copied to +0x60)
alignas(16) static int fin[0x40];                // the settlement call's block
alignas(16) static unsigned char fin_arg[0x40];  // its argument: the final pair in the arg rows (37AA90's too)
static s11::Duel duel;
static Round rounds[kBlockRounds];
static Combo combo[kBlockRounds];
static int pre_hp[2][kMembers],disp_hp[2][kMembers];   // members' HP before the block on stage / as the stage shows now
static Obj arg_person[2],scene,member[2][kMembers],fin_person[2];
static unsigned char saved_f1[2],member_f1[2][kMembers];
static unsigned entry_serial,seen_serial,row_of_side[2],side_of_row[2],player_side;
static bool entry_ok,decided,on,engine_on,ended,bailed,holding,hold_due,auto_original,auto_used,final_ready,applied,applied_twice,end_capped;
static bool shown[2][kMembers];
static int block_base;                    // engine rounds before the block on stage (its round k = block_base + k)
static bool number_hidden;                // the gauge's round-number nodes are ours (hidden) this scene
static bool number_logged,bars_logged;
static unsigned number_frames,number_seen;   // number_seen: digit nodes showing when first hidden (bit per kDigitNodes entry)
static unsigned reshow_frames,reshow_mask;    // local299: frames a hidden digit node showed again before our hide, which ones
static bool reshow_logged;
static int blk_morale[2],disp_morale[2];  // 투지 before the block on stage / as the stage shows now (with disp_hp)
static int seated[2],block_n;
static unsigned kind_seen[2];   // duel_manual_kind: officer id + 1 already logged for the seat
// stance poses (pose_step)
struct PoseSeen {Obj entry;float timer;};
static PoseSeen pose_seen[2];   // per seat side (rps: both seats play their action's pose)
struct PoseHit {Obj q,e;int id,to,act;bool hurt;};   // the attack / reaction request of a seat that fired on this tick, and what its action gives
struct PoseWait {bool on;Obj seat,entry;int id;float at;alignas(16) unsigned char req[32];};   // a clip of a planned 합 that starts late: a copy of its request, its seat and slot entry, the id, its frame
static PoseWait pose_wait[2];
// one play a clip (local621, sc::pose_len): the clip a seat shows now ends at `at` (pose_clock); then its rider goes back to the
// riding stance through a copy of the request that started it. A new request of the seat replaces it.
struct PoseOnce {bool on;Obj seat,entry;int id;float at;alignas(16) unsigned char req[32];};
static PoseOnce pose_once[2];
static PoseWait pose_late[2];         // local624: the strike of a 급소 scene (state 0xE, sc::kPoseLateHeavy), `at` on pose_clock
static bool start_hp_shown;          // local624: the seats got the relay's start HP before the gauge showed them
static float pose_clock;             // frames (60 a second) the scene ticked, by the wall clock
static LARGE_INTEGER pose_qpc;
static sc::RoundPlan pose_plan{false,{0,0},sc::kPoseHit,sc::kPoseEnd};
static float pose_elapsed,pose_last;                // the planned 합's own frames (the state timer's steps added up); the timer as the last tick left it
static bool pose_planned;                           // one plan a 합
static unsigned pose_waits;                         // ticks the state timer was kept in this 합
static Obj pose_back_seat;           // read-back of the last fire on the next tick (diagnostics)
static int pose_back_id;
static unsigned pose_fired,pose_logs,req_logs;
static const unsigned kPoseLogs=400,kReqLogs=120;
static unsigned blocks,holds,clicks,polls,natives,autos,swaps,joins,rebuilds,state_logs,last_state,records,combos;
// flow (local305)
static bool vis[NCount],en[NCount];
static bool flow_on;                 // a 합 was played from a hold: the strip takes clicks between holds too
static int cmd_act;                  // rps: the action kept for every 합 (s11::Act 0..5) until the player picks another
static int pend,pend_who;            // a 필살 (4..8) or 교대 (9) for the next 합 (-1 none; a join hold's pick), the 교대's member
static bool auto_on;                 // 자동: the engine plays the player's side
static int want_hold;                // sc::HoldSpecial / HoldSwap pressed during a 합 (HoldGap none)
static int hold_kind;                // this hold's sc::HoldKind
static int list_open,pick,pm_n,pm[2];   // the list up (0 none, 1 필살, 2 교대 members), the picked place (-1), the members listed
static bool join_hold,hold_clicked;  // this hold is a join's / a click in this hold
static int join_peeked[2];   // the joiner seated per side (-1)
static bool join_own;          // local626: this join hold's joiner is (also) the player's
static ULONGLONG t_round_start,t_round_end;   // the 합 on stage started / the last one ended (0 none)
static unsigned setup_ms,round_ms,gap_holds,full_holds,join_holds,join_misses;
static unsigned auto_flows;   // local308: 합 played straight on under 자동 (no gap); local312 also the installer's 「없음」 gap
// hold
static ULONGLONG hold_start;
static unsigned hold_frames;
static float pc_x,pc_z,ph,ph0,ride_t;                 // the pair's middle, heading now / at the ride start, seconds circled (local307: a gap's straight ride does not count)
static float hs_cx,hs_cz,hs_h,hs_f[2],hs_l[2],hs_dh[2];   // the pair as the original seated it (untouched: the release puts it back)
static float off_f[2],off_l[2],off_dh[2],off0_f[2],off0_l[2],off0_dh[2];   // each seat in the pair's frame (forward, left, heading) now / at the ride start
static bool side_wait,verify_due,flipped,orig_ok,heading_forced,cam_dead;   // flipped (local307): our camera moved to the player's side
static bool gap_shifted;   // local307: this hold's gap start was placed (gap_start)
static unsigned gap_left_ms;   // local308: the gap's time left at that cut (duel_manual_arrive: how much of a short gap was filmed)
static unsigned side_mode,side_tries,eye_clamps,ground_misses,snaps;   // side_mode HoldCam (0 not decided yet)
static float cam_uT,cam_vT,cam_yT,cam_D,ground_last;   // the side camera's aim in the pair's frame and distance
alignas(16) static float orig_eye[4],orig_q[4];        // the original camera at the decision (put back if the side camera fails)
static LARGE_INTEGER qpc_last,qpc_freq;
// the camera's projection (one run): scales, screen right = rside * cross(view, up) (0 = not read yet). abs_dead: a written rotation read
// back off once (no rotation writes for the run: the follow camera).
static bool abs_dead;
static unsigned qraw_logs;
static float cam_xs,cam_ys,cam_rside;
// local307: the side our camera sits on, cs = cam_side * (-f.z, f.x) (local298-306: always cam_rside, the pair turned around instead)
static float cam_side=1.0f;
static unsigned seat_logs,arrive_logs;
// local300 hold distance: the original's eye-to-pair distance measured at the scene's first hold, the distance in use (local301: fixed kHoldDist)
static bool orig_measured;
static float orig_dist,hold_D;
// the follow camera (the original rotation): its view forward (block), the eye we left, writes this hold, frames with the pair off view;
// fol_dead: the eye did not take (run), fol_stopped: this hold's ride ended for a lost pair
static bool fol_f_ok,fol_written,fol_dead,fol_stopped;
static float fol_f[3];
// the original view at the hold decision (its block's forward / up; local299: 30 degrees down at every hold start, the getter identity)
static bool dec_ok;
static float dec_f[3],dec_u[3];
alignas(16) static float fol_last[4];
static unsigned fol_frames,fol_off;
// the ride this hold: frames, length, each seat's height over its ground (lowest / highest)
static unsigned ride_frames;
static float ride_len,ride_dmin,ride_dmax;
// window and clicks
static Obj pane,btn[NCount];
static bool ov_mode,ov_dead,ov_seen;   // local299: the pane is the drawn window's click catcher / the overlay drew nothing (this scene) /
                                       // it drew since this show
static int gx[NCount],gy[NCount],gw[NCount],gh[NCount];
static unsigned bind_mask;
static wchar_t label[NCount][64];
static volatile LONG native_bits;
static bool was_down[2];
static int press_node[2];
static ULONGLONG last_ms[NCount];
// caption
static Obj cap_pane;
static wchar_t cap_text[128];
static bool cap_want,cap_shown;
static ULONGLONG cap_until;
static unsigned cap_builds;
// settlement (adjusted 3747A0 call)
static int *force_block;
static DWORD force_thread;
static int force_target[2];
static unsigned force_hits,onehit_skips;
static bool force_raise;

static Obj seat(Obj m,unsigned side) {return dm::slot_of(m,side);}
static unsigned seat_hp(Obj m) {return (dword(seat(m,0),0x3C)<<16)|(dword(seat(m,1),0x3C)&0xFFFF);}
static void set_state(Obj m,int state) {fn<void(__fastcall *)(Obj,int,int)>(dm::kSetState)(m,state,1);}
static int stat(Obj p,int which) {return fn<int(__fastcall *)(Obj,int,int)>(dm::kStat)(p,which,0xFFF);}
static int clamp_hp(int v) {return v<0?0:v>100?100:v;}
static int *row_of(int *b,unsigned side) {return b+sc::row_base(static_cast<int>(row_of_side[side]));}
// 37A820: a round with code 3 in either row plays as state 0xE, code 1 as 0xD, anything else 0xB (round 1 of a block here).
static int kind_of(const int *b) {
    const int a=b[sc::row_base(0)+0x11],c=b[sc::row_base(1)+0x11];
    return a==3 || c==3?0xE:a==1 || c==1?0xD:0xB;
}
// Row copy +0x48 and HP +0x3C (max +0x40 raised) of both seats from a block: HP before round 1, or the final HP.
static void seat_rows(Obj m,const int *block,bool final_hp) {
    for(unsigned s=0;s<2;++s) {
        Obj x=seat(m,s);
        const int *r=block+sc::row_base(static_cast<int>(row_of_side[s]));
        memcpy(x+0x48,r,0x58);
        const unsigned hp=static_cast<unsigned>(clamp_hp(final_hp?r[3]:r[4]));
        dm::put32(x,0x3C,hp);if(dword(x,0x40)<hp)dm::put32(x,0x40,hp);
    }
}
static void put_block(Obj m,const int *b,bool final_hp) {memcpy(m+0x60,b,0xC0);seat_rows(m,b,final_hp);}
static bool pages(Obj m) {   // 3 resets the round banner counter (+0x1B4), 4 shows the gauge again (827270), as duel_multi play()
    Obj d2=pointer(m,0x5A0),ctx=dm::ui_context();
    const bool ok=d2 && ctx && dword(d2,0)>=1 && dword(d2,0)<=4;
    if(ok) {fn<void(__fastcall *)(Obj,unsigned,Obj)>(dm::kPage)(d2,3,ctx);fn<void(__fastcall *)(Obj,unsigned,Obj)>(dm::kPage)(d2,4,ctx);}
    return ok;
}
static bool page4(Obj m) {   // what 37D1C0 calls before the next round (827790 page 4)
    Obj d2=pointer(m,0x5A0),ctx=dm::ui_context();
    const bool ok=d2 && ctx && dword(d2,0)>=1 && dword(d2,0)<=4;
    if(ok)fn<void(__fastcall *)(Obj,unsigned,Obj)>(dm::kPage)(d2,4,ctx);
    return ok;
}
static void gauge_refresh(Obj m) {   // the original gauge reads both seats through +0x180 / +0x188 (8269A0)
    Obj d2=pointer(m,0x5A0),page=d2 && dword(d2,0)==4?pointer(d2,0x30):nullptr,g=page?pointer(page,0x1C8):nullptr;
    if(g)dm::gauge_fill(g);
}
// ---- own round number and 투지 bars (local298, user 「숫자그림 1~5합 … 확장」, 「투지 … 노란색바로 하자」; drawing: native_duel_digits.inl,
// overlay row duel_digits) ----
// From the round setup (state 9) to the result (0x11) of a relay scene the gauge's round markers and digit nodes (kDigitNodes) are
// hidden every frame and duel_digits draws the round on stage over the medallion on a disc of the medallion's colour (local299: it
// covers the original digit even if its animation shows the node again between our hide and the frame; duel_manual_number3 counts
// that): the next engine round while a hold is on or due, else the block's first engine round + the round in the block (+0x4A8). The
// medallion's other nodes (0x35, 0x38-0x3B; 8269A0 shows 0x35 on every refresh, 400 x 216) stay as the original sets them; logged once a
// scene (duel_manual_number2). Place: the centre of node kNumberNode (92F050 and its size, as Layout's ui_node_rects reads a table
// node) inside kNumberBox, else kNumberX / Y. Nothing hidden (no UI scope, no gauge) or the drawing off for the process: the original
// digits stay. From the result on the digits stay hidden and nothing is drawn (the original digit would be the block's own 1-5). A
// bail or the original scene shows again the digit nodes that were showing when they were first hidden (the original's next round
// update sets its own); at the scene's end the gauge goes with the scene.
// 투지 bars: once the engine runs, while the number is drawn: under the HP bar frames (nodes kHpFrame, else kHpFrameAt), the side the
// gauge shows in that half (+0x180 left, +0x188 right); the 투지 of the round on stage (disp_morale, set with disp_hp) or, while a
// hold is on or due, the engine's; red = the player's 필살 picked in the hold's list or pending (local305).
static Obj gauge_of(Obj m) {   // the original duel gauge (page 1-4 +0x1C8, as duel_multi's bar tick)
    Obj d2=pointer(m,0x5A0);
    const unsigned page_no=d2?dword(d2,0):0u;
    Obj page=page_no>=1 && page_no<=4?pointer(d2,0x30):nullptr;
    return page?pointer(page,0x1C8):nullptr;
}
static Obj table_node(Obj g,int id) {   // table +0x130: count +0x10, nodes +8 (the caller holds SEH)
    Obj table=g+0x130;
    if(id<0 || dword(table,0x10)<=static_cast<unsigned>(id))return nullptr;
    Obj nodes=pointer(table,8);
    return nodes?pointer(nodes,static_cast<unsigned>(id)*8):nullptr;
}
static bool node_rect(Obj g,int id,int r[4]) {   // left, top, width, height in 1920 x 1080 units
    __try {
        Obj nd=table_node(g,id);
        if(!nd || !kNodePos)return false;
        const unsigned long long xy=fn<unsigned long long(__fastcall *)(Obj)>(kNodePos)(nd);
        float sx=dm::flt(nd,0xFC),sy=dm::flt(nd,0x100);
        if(!(sx>1e-3f))sx=dm::flt(nd,0xF4);
        if(!(sy>1e-3f))sy=dm::flt(nd,0xF8);
        r[0]=static_cast<int>(static_cast<unsigned>(xy));r[1]=static_cast<int>(static_cast<unsigned>(xy>>32));
        r[2]=static_cast<int>(static_cast<float>(*reinterpret_cast<const short *>(nd+0xF0))*sx);
        r[3]=static_cast<int>(static_cast<float>(*reinterpret_cast<const short *>(nd+0xF2))*sy);
        return true;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
static unsigned node_shown(Obj g,const int *ids,int n) {   // bit i = node ids[i] is not hidden (+0x104 bit 0x40, ACC350)
    unsigned mask=0;
    __try {for(int i=0;i<n && i<32;++i){Obj nd=table_node(g,ids[i]);if(nd && !(dword(nd,0x104)&0x40))mask|=1u<<i;}}
    __except(EXCEPTION_EXECUTE_HANDLER) {mask|=1u<<31;}
    return mask;
}
// duel_manual_number3 (once a scene, when the number ends): army frames a hidden digit node showed again (cap 65535), value which
// (bit per kDigitNodes entry), hex frames with a number.
static void reshow_log() {
    if(!number_logged || reshow_logged)return;
    reshow_logged=true;
    log_event("duel_manual_number3",reshow_frames<65535u?reshow_frames:65535u,reshow_mask,number_frames==~0u?0u:number_frames);
}
static void number_forget() {   // the scene (and its gauge) is gone
    const int none[2]={0,0};
    duel_digits::publish(0,0.0f,0.0f);duel_digits::publish_bars(false,none,none);duel_digits::clear_sticker();duel_digits::clear_cells();duel_digits::clear_badge();number_hidden=false;
    reshow_log();
}
// duel_manual_number: army 1 = first number of the scene | place << 4 (1 node, 2 fixed) | digit nodes hidden << 8, value the number,
// hex node left | top << 16 (1920 x 1080); army 2 = the digits given back (value 1 bail, 2 original scene), hex frames with a number |
// nodes shown again << 16; army 3 = nothing could be hidden (value page), once a scene. 8 / 9: native_duel_digits.inl.
// duel_manual_number2 (once a scene, before the first hide): army state, value nodes kMedalNodes not hidden (bit per node, bit 31 =
// fault), hex round +0x4A8.
static void number_restore(Obj m,unsigned why) {
    const int none[2]={0,0};
    duel_digits::publish(0,0.0f,0.0f);duel_digits::publish_bars(false,none,none);duel_digits::clear_badge();
    reshow_log();
    if(!number_hidden)return;
    number_hidden=false;
    unsigned back=0;
    Obj g=gauge_of(m);
    if(g) {
        layout_client::UiScope scope(dm::kOwner);
        if(scope.ok)for(int i=0;i<kDigitCount;++i)if((number_seen>>i)&1u && layout_client::ui_node_visible(g,kDigitNodes[i],1)==0)++back;
    }
    log_event("duel_manual_number",2,why,(number_frames&0xFFFF)|(back<<16));
}
static int red_cost() {   // local305: the 필살 picked in the hold's list, else the one pending for the next 합 (local306: or 퇴각)
    if(list_open==1 && pick>=0 && pick<5 && duel_digits::kListSpc[pick]>=0)return sc::kPlanCost[duel_digits::kListSpc[pick]];
    if(list_open==3 && pick==0)return sc::kPlanCost[sc::kCmdRetreat];
    return sc::plan_special(pend) || sc::plan_retreat(pend)?sc::kPlanCost[pend]:0;
}
// duel_manual_bars (once a scene): army 1 | place << 4 (1 nodes, 2 fixed) | left side << 8, value left bar x | y << 16, hex right bar
// x | y << 16 (1920 x 1080).
static void bars_step(Obj m,Obj g) {
    const int none[2]={0,0};
    if(!engine_on || !g) {duel_digits::publish_bars(false,none,none);return;}
    Obj left_seat=pointer(g,0x180);
    const unsigned left=left_seat==seat(m,1)?1u:0u;
    int fr[2][4];
    bool nodes=true;
    for(int h=0;h<2;++h) {
        int *r=fr[h];
        if(!node_rect(g,kHpFrame[h],r) || r[2]<200 || r[2]>700 || r[3]<4 || r[3]>60 || r[1]<20 || r[1]>240 || r[0]<0 || r[0]+r[2]>1920) {
            nodes=false;
            for(int k=0;k<4;++k)r[k]=kHpFrameAt[h][k];
        }
    }
    for(int h=0;h<2;++h)duel_digits::place_bar(h,static_cast<float>(fr[h][0]+1),static_cast<float>(fr[h][1]+fr[h][3]+kBarGap),
                                               static_cast<float>(fr[h][2]-2),static_cast<float>(kBarH));
    int morale[2],red[2]={0,0};
    for(int h=0;h<2;++h) {
        const unsigned s=h==0?left:1u-left;
        morale[h]=holding || hold_due?duel.side[s].morale:disp_morale[s];
        if(s==player_side)red[h]=red_cost();
    }
    duel_digits::publish_bars(true,morale,red);
    if(!bars_logged) {
        bars_logged=true;
        log_event("duel_manual_bars",1|(nodes?1u<<4:2u<<4)|(left<<8)|(left_seat!=seat(m,0) && left_seat!=seat(m,1)?1u<<12:0u),
                  (static_cast<unsigned>(fr[0][0])&0xFFFF)|((static_cast<unsigned>(fr[0][1]+fr[0][3]+kBarGap)&0xFFFF)<<16),
                  (static_cast<unsigned>(fr[1][0])&0xFFFF)|((static_cast<unsigned>(fr[1][1]+fr[1][3]+kBarGap)&0xFFFF)<<16));
    }
}
static void number_step(Obj m,unsigned state,unsigned round) {
    const int none[2]={0,0};
    if(bailed || !on) {number_restore(m,bailed?1u:2u);return;}
    if(state<9 || duel_digits::broken()) {duel_digits::publish(0,0.0f,0.0f);duel_digits::publish_bars(false,none,none);return;}
    Obj g=gauge_of(m);
    if(!g){duel_digits::publish(0,0.0f,0.0f);duel_digits::publish_bars(false,none,none);return;}
    if(!number_hidden && !number_logged) {
        number_logged=true;
        number_seen=node_shown(g,kDigitNodes,kDigitCount);
        log_event("duel_manual_number2",state,node_shown(g,kMedalNodes,static_cast<int>(sizeof kMedalNodes/sizeof kMedalNodes[0])),round);
    }
    if(number_hidden) {   // shown again since our last hide (the original's animation or refresh)
        const unsigned again=node_shown(g,kDigitNodes,kDigitCount)&~(1u<<31);
        if(again){++reshow_frames;reshow_mask|=again;}
    }
    unsigned hidden=0;
    {
        layout_client::UiScope scope(dm::kOwner);
        if(scope.ok)for(int n:kDigitNodes)if(layout_client::ui_node_visible(g,n,0)==0)++hidden;
    }
    if(!hidden) {   // the original digits stay; nothing over them
        duel_digits::publish(0,0.0f,0.0f);duel_digits::publish_bars(false,none,none);
        if(!number_hidden && number_frames!=~0u){number_frames=~0u;log_event("duel_manual_number",3,dword(pointer(m,0x5A0),0),0);}
        return;
    }
    if(number_frames==~0u)number_frames=0;
    number_hidden=true;
    if(state>=0x11){duel_digits::publish(0,0.0f,0.0f);duel_digits::publish_bars(false,none,none);return;}
    float x=kNumberX,y=kNumberY;
    int r[4]={0,0,0,0};
    bool node=node_rect(g,kNumberNode,r);
    if(node) {
        x=static_cast<float>(r[0])+static_cast<float>(r[2])*0.5f;y=static_cast<float>(r[1])+static_cast<float>(r[3])*0.5f;
        node=x>kNumberBox[0] && x<kNumberBox[2] && y>kNumberBox[1] && y<kNumberBox[3];
    }
    if(!node){x=kNumberX;y=kNumberY;}
    const int now=holding || hold_due?duel.round+1:block_base+static_cast<int>(round);
    const unsigned n=now<1?1u:now>99?99u:static_cast<unsigned>(now);
    duel_digits::publish(n,x,y);
    bars_step(m,g);
    if(!number_frames++)
        log_event("duel_manual_number",1|(node?1u<<4:2u<<4)|(hidden<<8),n,(static_cast<unsigned>(r[0])&0xFFFF)|((static_cast<unsigned>(r[1])&0xFFFF)<<16));
}
// Every HP column at hp[side], round codes 0, W/L 2/2 (a valid pair until the settlement), no 일격.
static void neutral(int *b,const int hp[2]) {
    memcpy(b,orig,sizeof orig);b[2]=0;
    for(unsigned s=0;s<2;++s) {
        int *r=row_of(b,s);
        r[0]=2;r[2]=r[3]=hp[s];
        for(int k=0;k<=kBlockRounds;++k)r[4+k]=hp[s];
        for(int k=1;k<=kBlockRounds;++k)r[0xA+k]=r[0x10+k]=0;
    }
}
static void name_of(Obj p,wchar_t *out,unsigned cap) {   // the person's name (230950, as the HUD), empty when missing
    const wchar_t *n=p && valid(p)?fn<const wchar_t *(__fastcall *)(Obj)>(dm::kName)(p):nullptr;
    unsigned i=0;
    if(n)for(;i+1<cap && n[i];++i)out[i]=n[i];
    out[i]=0;
}
static void reset() {   // per scene; the entry snapshot (orig, arg_person, saved_f1, entry_serial) belongs to entry()
    scene=nullptr;decided=on=engine_on=ended=bailed=holding=hold_due=auto_original=auto_used=final_ready=applied=applied_twice=end_capped=false;
    number_forget();block_base=0;number_frames=number_seen=reshow_frames=reshow_mask=0;number_logged=bars_logged=reshow_logged=false;
    memset(blk_morale,0,sizeof blk_morale);memset(disp_morale,0,sizeof disp_morale);
    memset(member,0,sizeof member);memset(member_f1,0,sizeof member_f1);memset(fin_person,0,sizeof fin_person);
    memset(shown,0,sizeof shown);memset(pre_hp,0,sizeof pre_hp);memset(disp_hp,0,sizeof disp_hp);memset(combo,0,sizeof combo);
    seated[0]=seated[1]=block_n=0;
    pose_seen[0]=pose_seen[1]={nullptr,0.0f};pose_back_seat=nullptr;pose_back_id=0;pose_fired=pose_logs=req_logs=0;kind_seen[0]=kind_seen[1]=0;pose_planned=false;start_hp_shown=false;pose_late[0].on=pose_late[1].on=false;pose_once[0].on=pose_once[1].on=false;pose_clock=0.0f;pose_qpc.QuadPart=0;pose_plan.on=false;pose_wait[0].on=pose_wait[1].on=false;pose_waits=0;pose_elapsed=pose_last=0.0f;
    flow_on=auto_on=join_hold=hold_clicked=false;cmd_act=s11::ActGuard;pend=pend_who=-1;join_own=false;
    want_hold=sc::HoldGap;hold_kind=sc::HoldStart;list_open=pm_n=0;pick=-1;pm[0]=pm[1]=join_peeked[0]=join_peeked[1]=-1;
    t_round_start=t_round_end=0;setup_ms=round_ms=gap_holds=full_holds=join_holds=join_misses=auto_flows=0;
    blocks=holds=clicks=polls=natives=autos=swaps=joins=rebuilds=state_logs=records=combos=snaps=0;last_state=~0u;
    hold_frames=0;side_mode=0;side_wait=verify_due=flipped=orig_ok=cam_dead=false;cam_side=1.0f;seat_logs=arrive_logs=0;
    orig_measured=false;orig_dist=hold_D=0.0f;ov_dead=false;
    cap_want=cap_shown=false;cap_builds=0;
    native_bits=0;force_block=nullptr;force_hits=onehit_skips=0;
}

// ---- engine (duel_s11_rules.h) ----
// San11's personality (0 소심 .. 3 저돌: strategy bundle, join HP 80 .. 50) has no San14 record (docs/MANUAL_DUEL.md 4): 무력 - 지력.
static int personality(Obj p) {const int d=stat(p,1)-stat(p,2);return d>=30?3:d>=10?2:d<=-20?0:1;}
// local301 duel traits (user 「개성효과 추천안」): 374440's power share of an officer, read as the original reads it: 26C070(무장, 0x1E,
// result, 0) leaves the effect value at result +0x78 (its result is 0x200 bytes on 374440's stack), 2C7810(무장, 0x1F) and the age
// 2A8090(무장) give the age step (duel_manual_script trait_power).
static int duel_power(Obj p) {
    alignas(16) unsigned char res[0x400]={};
    fn<void(__fastcall *)(Obj,int,void *,int)>(GA(GA_26C070))(p,0x1E,res,0);
    int e=0;memcpy(&e,res+0x78,sizeof e);
    const bool has=fn<int(__fastcall *)(Obj,int)>(GA(GA_2C7810))(p,0x1F)!=0;
    return sc::trait_power(e,has,has?fn<int(__fastcall *)(Obj)>(GA(GA_2A8090))(p):0);
}
// Roster: slot 0 the seated duelist (start HP = the original block's row +2, the +0xF1 before 376020's 3747A0), slots 1-2 duel_multi's
// extras of this scene that ride a slot with a model (their own +0xF1). Relations stay at the engine's defaults (JoinRel all 0: any
// bench fighter may step in from 6 landed hits on with 37 %, gated by its HP and personality); the San14 relation map waits for the
// user (docs/MANUAL_DUEL.md 4). duel_manual_fighter (per member): army side | slot << 4 | personality << 8 | injury << 12 | player
// side << 16, value id | 무력 << 16, hex start HP.
static bool eng_start(Obj m) {
    duel=s11::Duel{};
    duel_digits::clear_badge();   // local313: a 연장 badge belongs to one duel
    const bool extras=dm::alive && dm::scene_manager==m;
    for(unsigned s=0;s<2;++s) {
        member[s][0]=pointer(seat(m,s),0xB0);
        member[s][1]=extras?dm::picked[0][s]:nullptr;member[s][2]=extras?dm::picked[1][s]:nullptr;
        for(unsigned i=1;i<kMembers;++i)if(member[s][i] && !dm::holder(m,s,member[s][i]))member[s][i]=nullptr;
        if(!member[s][1]){member[s][1]=member[s][2];member[s][2]=nullptr;}
        s11::Side &sd=duel.side[s];
        sd.count=0;
        for(unsigned i=0;i<kMembers;++i) {
            Obj p=member[s][i];
            if(!p)break;
            const int hp=clamp_hp(i?static_cast<int>(static_cast<unsigned char>(p[0xF1])):orig[sc::row_base(static_cast<int>(row_of_side[s]))+2]);
            const unsigned injury=static_cast<unsigned char>(p[0x161]);
            s11::Fighter &f=sd.f[i];
            f.id=static_cast<int>(dm::id_of(p));f.str=stat(p,1);f.hp=sc::start_hp(hp);   // member_f1 keeps the original +0xF1
            f.injury=injury>3?3:static_cast<int>(injury);f.personality=personality(p);
            f.power=duel_power(p);
            member_f1[s][i]=static_cast<unsigned char>(hp);
            ++sd.count;
            log_event("duel_manual_fighter",s|(i<<4)|(static_cast<unsigned>(f.personality)<<8)|(static_cast<unsigned>(f.injury)<<12)|(player_side<<16),
                      dm::id_of(p)|(static_cast<unsigned>(f.str)<<16),static_cast<unsigned>(hp)|(static_cast<unsigned>(f.power)<<8));
        }
        seated[s]=0;shown[s][0]=true;
    }
    if(!duel.side[0].count || !duel.side[1].count)return false;
    {   // local301 first pair's entry cut (duel_manual_script entry_cut); +0xF1 / member_f1 keep the entry HP (settlement, bail)
        const int a=duel.side[0].f[0].str,b=duel.side[1].f[0].str;
        if(a!=b) {
            const unsigned weak=a<b?0u:1u;
            s11::Fighter &f=duel.side[weak].f[0];
            const int before=f.hp,cut=sc::entry_cut(weak?a:b,weak?b:a);
            f.hp=sc::entry_hp(before,cut);
            log_event("duel_manual_entry",weak|(static_cast<unsigned>(cut&0xFF)<<8),static_cast<unsigned>(before)|(static_cast<unsigned>(f.hp)<<8),
                      static_cast<unsigned>(a)|(static_cast<unsigned>(b)<<8));
        }
    }
    duel.cfg.drop_swap_on_join=true;   // local298: a 교대 queued for a join 합 is dropped
    duel.cfg.join_cut_den=sc::kEntryDen;   // local303 (user 「무장이 난입할때도 적용해주면 안되나? 교대할때는 적용X」): a join's pair, the entry cut's rule
    duel.cfg.swap_limit=1;   // local305 (user 「교체는 1회로 제한하자」, 1A): one switch per side a duel, the computer's too; joins do not count
    duel.cfg.dmg_num=duel.cfg.dmg_den=1;   // local305 (3A): non-special damage as San11 (local298-304: 2/3)
    duel.cfg.retreat=true;   // local306 (「1B 2A 3A 4A」): San11's retreat for both sides (투지 100), end HP by retreat_end
    duel.cfg.rps=true;       // user 2026-12-11 (「일기토는 가위 바위 보구조」, 「6개 한번에 가자」): the six-action exchange, no stances
    {   // local312: the 합 cap by the scene's fighters and its one extension from 4 (duel_manual_script relay_round_cap; local298-311: 30).
        // duel_manual_cap: army fighters, value cap, hex extension 합 | percent << 8
        const int fighters=duel.side[0].count+duel.side[1].count;
        duel.cfg.round_cap=sc::relay_round_cap(fighters);duel.cfg.round_ext=sc::relay_round_ext(fighters);duel.cfg.round_ext_pct=sc::kRoundExtPct;
        log_event("duel_manual_cap",static_cast<unsigned>(fighters),static_cast<unsigned>(duel.cfg.round_cap),
                  static_cast<unsigned>(duel.cfg.round_ext)|(static_cast<unsigned>(duel.cfg.round_ext_pct)<<8));
    }
    s11::start(duel,static_cast<std::uint32_t>(GetTickCount64())^(dm::scene_serial*0x9E3779B9u));
    cmd_act=s11::ActGuard;   // rps: 수비 lit at the start (local305-545: the engine's start stance)
    for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i)disp_hp[s][i]=duel.side[s].f[i].hp;
    engine_on=true;
    return true;
}
// local303 duel_manual_join_cut (a join's 무력-gap cut, s11 join_cut): army side cut | slot << 4 | joined sides << 8 (bit 0 side 0, bit
// 1 side 1) | round << 12, value HP before | cut << 8, hex the cut fighter's 무력.
static void eng_round(const int cmd[2],Round &o) {
    int pre[2][kMembers];
    for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i)pre[s][i]=duel.side[s].f[i].hp;
    o.r=s11::step(duel,cmd);
    for(unsigned s=0;s<2;++s) {
        for(unsigned i=0;i<kMembers;++i)o.hp[s][i]=duel.side[s].f[i].hp;
        const s11::SideResult &sr=o.r.side[s];
        const int a=sr.active;
        // a joiner the join cut hit comes in at its HP after the cut (the opponent's cut shows with the round's damage)
        o.hp_in[s]=a>=0 && a<kMembers?pre[s][a]-(sr.join_in==a?sr.join_cut:0):sr.hp;
        if(sr.join_cut>0) {
            const int slot=sr.swap_out>=0?sr.swap_out:a;
            const unsigned joined=(o.r.side[0].join_in>=0?1u:0u)|(o.r.side[1].join_in>=0?2u:0u);
            log_event("duel_manual_join_cut",s|((static_cast<unsigned>(slot)&0xF)<<4)|(joined<<8)|((static_cast<unsigned>(duel.round)&0xFF)<<12),
                      (slot>=0 && slot<kMembers?static_cast<unsigned>(pre[s][slot])&0xFF:0u)|(static_cast<unsigned>(sr.join_cut&0xFF)<<8),
                      slot>=0 && slot<kMembers?static_cast<unsigned>(duel.side[s].f[slot].str):0u);
        }
    }
}
// duel_manual_cmd (per 합): army engine round | player command << 8 (5 bits since rps, 31 computer) | special side 0 << 13 | side 1 << 17
// (0xF none) | failed side 0 << 21 | side 1 << 22 | swap side 0 << 23 | side 1 << 24 | join side 0 << 25 | side 1 << 26 | finished << 27,
// value damage side 0 | side 1 << 8 | action + 1 side 0 << 16 | side 1 << 20 (0 none; local305-545 the stances) | fighter side 0 << 24 |
// side 1 << 28, hex HP side 0 | side 1 << 8 | 투지 side 0 / 2 << 16 | side 1 / 2 << 24.
// duel_manual_rps (a 합 with the rps exchange): army engine round | action side 0 << 8 | side 1 << 12 | crit side 0 << 16 | side 1 << 17 |
// code side 0 << 18 | side 1 << 20 | player side << 22 | played by the computer side 0 << 23 | side 1 << 24, value damage side 0 | side
// 1 << 8 | 투지 gained side 0 << 16 | side 1 << 24 (0..255), hex the engine's memory of the player's actions (read[] of the computer side,
// 5 bits each).
static int play_round(int cmd,int who) {   // local305: the engine's next 합 into rounds[0] (cmd -1 = the computer); 1, or 0 after the end
    for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i)pre_hp[s][i]=duel.side[s].f[i].hp;
    const int pre_morale[2]={duel.side[0].morale,duel.side[1].morale};
    if(duel.finished)return 0;
    int c[2]={s11::CmdAi,s11::CmdAi};
    c[player_side]=cmd;
    if(cmd==s11::CmdSwap)duel.swap_pick[player_side]=who;
    Round &R=rounds[0];
    eng_round(c,R);
    const s11::SideResult &a=R.r.side[0],&b=R.r.side[1];
    auto sp=[](int v){return v<0?0xFu:static_cast<unsigned>(v)&0xFu;};
    log_event("duel_manual_cmd",(static_cast<unsigned>(duel.round)&0xFF)|((cmd<0?31u:static_cast<unsigned>(cmd)&31u)<<8)|(sp(a.special)<<13)|(sp(b.special)<<17)|
                  (a.special_failed?1u<<21:0u)|(b.special_failed?1u<<22:0u)|(a.swap_in>=0?1u<<23:0u)|(b.swap_in>=0?1u<<24:0u)|
                  (a.join_in>=0?1u<<25:0u)|(b.join_in>=0?1u<<26:0u)|(R.r.finished?1u<<27:0u),
              (static_cast<unsigned>(a.damage)&0xFF)|((static_cast<unsigned>(b.damage)&0xFF)<<8)|((static_cast<unsigned>(a.act+1)&0xF)<<16)|
                  ((static_cast<unsigned>(b.act+1)&0xF)<<20)|((static_cast<unsigned>(a.active)&0xF)<<24)|((static_cast<unsigned>(b.active)&0xF)<<28),
              (static_cast<unsigned>(a.hp)&0xFF)|((static_cast<unsigned>(b.hp)&0xFF)<<8)|((static_cast<unsigned>(a.morale/2)&0xFF)<<16)|((static_cast<unsigned>(b.morale/2)&0xFF)<<24));
    if(a.act>=0 || b.act>=0) {
        const int other=static_cast<int>(player_side^1u);
        unsigned mem=0;
        for(int k=0;k<s11::ActCount;++k)mem|=(static_cast<unsigned>(duel.side[other].read[k])&31u)<<(5*k);
        auto gained=[&](unsigned s){const int g=R.r.side[s].morale-pre_morale[s];return static_cast<unsigned>(g<0?0:g>255?255:g);};
        log_event("duel_manual_rps",(static_cast<unsigned>(duel.round)&0xFF)|((static_cast<unsigned>(a.act)&0xF)<<8)|((static_cast<unsigned>(b.act)&0xF)<<12)|
                      (a.crit?1u<<16:0u)|(b.crit?1u<<17:0u)|((static_cast<unsigned>(a.code)&3)<<18)|((static_cast<unsigned>(b.code)&3)<<20)|(player_side<<22)|
                      (c[0]==s11::CmdAi?1u<<23:0u)|(c[1]==s11::CmdAi?1u<<24:0u),
                  (static_cast<unsigned>(a.damage)&0xFF)|((static_cast<unsigned>(b.damage)&0xFF)<<8)|(gained(0)<<16)|(gained(1)<<24),mem);
    }
    // local306 duel_manual_crit (a critical move, San11 0x509480): army side | move << 4 (5 연속 공격, 6 자동 견수, 7 투지 상승) | engine
    // round << 8, value damage dealt | hits << 8 | landed << 12, hex guard side 0 | side 1 << 8 | the side's 투지 / 2 << 16.
    // duel_manual_retreat: army side | played by the computer << 4 | winner << 8 (2 draw) | engine round << 12, value HP before | HP
    // after << 8 | cut << 16, hex the other fighter's HP | the side's 투지 / 2 after << 8.
    for(unsigned s=0;s<2;++s) {
        const s11::SideResult &sr=R.r.side[s];
        if(sr.move>=5 && sr.move<=7)
            log_event("duel_manual_crit",s|(static_cast<unsigned>(sr.move)<<4)|((static_cast<unsigned>(duel.round)&0xFF)<<8),
                      (static_cast<unsigned>(sr.damage)&0xFF)|((static_cast<unsigned>(sr.hits)&0xF)<<8)|((static_cast<unsigned>(sr.landed)&0xF)<<12),
                      (static_cast<unsigned>(duel.side[0].guard)&0xFF)|((static_cast<unsigned>(duel.side[1].guard)&0xFF)<<8)|((static_cast<unsigned>(duel.side[s].morale/2)&0xFF)<<16));
        if(sr.special==3) {
            const int a0=sr.active>=0 && sr.active<kMembers?sr.active:0;
            log_event("duel_manual_retreat",s|(c[s]==s11::CmdAi?1u<<4:0u)|((static_cast<unsigned>(duel.winner)&0xF)<<8)|((static_cast<unsigned>(duel.round)&0xFF)<<12),
                      (static_cast<unsigned>(pre_hp[s][a0])&0xFF)|((static_cast<unsigned>(sr.hp)&0xFF)<<8)|((static_cast<unsigned>(sr.retreat_cut)&0xFF)<<16),
                      (static_cast<unsigned>(R.r.side[s^1u].hp)&0xFF)|((static_cast<unsigned>(sr.morale/2)&0xFF)<<8));
        }
    }
    return 1;
}
// The block of rounds[0..n): per side the fighter of each round (HP before round 1 = the round-1 fighter's), damage dealt, codes
// (special presentation: duel_manual_script special_codes). Rounds after the end of the duel keep the last HP with no damage. A 무쌍
// that dealt damage is split into 회심 hits (musou_split): the block holds the first one, the round end replays the rest (combo_next).
static void build_block(int n) {
    memcpy(blk,orig,sizeof blk);blk[2]=0;
    memset(combo,0,sizeof combo);
    int code[kBlockRounds][2]={};
    for(int k=0;k<n;++k) {
        const s11::SideResult &a=rounds[k].r.side[0],&b=rounds[k].r.side[1];
        const int sp[2]={a.special,b.special},dmg[2]={a.damage,b.damage};
        code[k][0]=a.code;code[k][1]=b.code;
        sc::special_codes(sp,dmg,code[k]);
    }
    for(unsigned s=0;s<2;++s) {
        int *r=row_of(blk,s);
        const int before=clamp_hp(rounds[0].hp_in[s]);
        r[0]=2;r[2]=r[4]=before;
        int hp=before;
        for(int k=1;k<=kBlockRounds;++k) {
            const bool played=k<=n;
            if(played)hp=clamp_hp(rounds[k-1].r.side[s].hp);
            r[4+k]=hp;
            r[0xA+k]=played?rounds[k-1].r.side[s].damage:0;
            r[0x10+k]=played?code[k-1][s]:0;
        }
        r[3]=hp;
    }
    for(int k=1;k<=n;++k)for(unsigned s=0;s<2;++s) {
        const s11::SideResult &sr=rounds[k-1].r.side[s];
        if(sr.special!=5 || sr.damage<=0)continue;
        const unsigned o=s^1u;
        int *ro=row_of(blk,o),*rs=row_of(blk,s);
        Combo &c=combo[k-1];
        c.n=sc::musou_split(clamp_hp(rounds[k-1].hp_in[o]),ro[4+k],c.seq);   // the receiver's own HP before the round (a swap-in's too)
        if(c.n<2){c.n=0;continue;}
        c.side=static_cast<int>(o);c.i=1;
        ro[4+k]=c.seq[1];rs[0xA+k]=c.seq[0]-c.seq[1];
    }
}

// ---- settlement ----
// The result +0xF1 is written by the original 3747A0 (after_duel then lifts it, local624, user 2026-12-17); the mod only puts
// back the pre-duel value 3747A0 reads as its start HP (the value 376020's own call replaced, as bail() does) and forces the damage
// columns of its own buffer `fin` (374A22 hook, force_damage). One adjusted call: rows p0 / p1, all damage forced so the call ends on
// t0 / t1; raise: a row whose start HP is below its target starts at the target (the bench draw's partner). False on a fault.
static bool calc_pair(Obj m,Obj p0,Obj p1,int t0,int t1,bool raise) {
    memcpy(fin_arg,m+0x20,sizeof fin_arg);
    *reinterpret_cast<Obj *>(fin_arg)=p0;*reinterpret_cast<Obj *>(fin_arg+8)=p1;
    force_target[0]=t0;force_target[1]=t1;force_raise=raise;
    memset(fin,0,sizeof fin);
    force_hits=onehit_skips=0;force_thread=GetCurrentThreadId();force_block=fin;
    bool fault=false;
    __try {fn<int *(__fastcall *)(int *,Obj)>(dm::kCalc)(fin,reinterpret_cast<Obj>(fin_arg));}
    __except(EXCEPTION_EXECUTE_HANDLER) {fault=true;}
    force_block=nullptr;force_raise=false;
    return !fault;
}
// Once, when the engine finished. First every member who fought and was swapped out (engine state 1): a forced draw against the
// other side's final fighter, so 3747A0 writes the engine HP into their +0xF1 and returns before 375340 (a draw: no death or capture
// roll, 3747A0 decompiled 2026-11-22). Then the final pair (which rewrites the partner's +0xF1). duel_manual_bench (per bench call):
// army side | slot << 4 | ok << 8 | fault << 12, value id | partner id << 16, hex start HP | target << 8 | +0xF1 after << 16.
// duel_manual_settle: army W/L match | final HP match << 1 | +0xF1 match << 2 | fault << 4 | forced columns << 8 | 일격 rolls skipped
// << 12 | winner << 16 (2 draw) | end reason << 20, value final HP row 0 | row 1 << 8 | +0xF1 row 0 << 16 | row 1 << 24, hex W/L row 0
// | row 1 << 4 | fate << 8 | outcome [0] << 16 | final pair changed << 24.
static bool settle(Obj m) {
    const int b0=sc::row_base(0),b1=sc::row_base(1);
    for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i) {
        Obj p=member[s][i];
        if(!p || static_cast<int>(i)==duel.side[s].active || duel.side[s].f[i].state!=1)continue;
        const unsigned o=1-s;
        const int oa=duel.side[o].active,t=clamp_hp(duel.side[s].f[i].hp);
        Obj q=member[o][oa];
        if(!q)return false;
        p[0xF1]=member_f1[s][i];q[0xF1]=member_f1[o][oa];
        const bool first=row_of_side[s]==0;
        const bool called=calc_pair(m,first?p:q,first?q:p,t,t,true);
        const unsigned after=static_cast<unsigned char>(p[0xF1]);
        const bool ok=called && fin[b0]==2 && fin[b1]==2 && fin[b0+3]==t && fin[b1+3]==t && static_cast<int>(after)==t && !fin[2] && force_hits;
        log_event("duel_manual_bench",s|(i<<4)|(ok?1u<<8:0u)|(called?0u:1u<<12),dm::id_of(p)|(dm::id_of(q)<<16),
                  static_cast<unsigned>(member_f1[s][i])|(static_cast<unsigned>(t)<<8)|(after<<16));
        if(!ok)return false;
    }
    int want_wl[2]={2,2},target[2]={0,0};
    for(unsigned s=0;s<2;++s) {
        const int a=duel.side[s].active;
        Obj p=member[s][a];
        const unsigned row=row_of_side[s];
        fin_person[row]=p;
        target[row]=clamp_hp(duel.side[s].f[a].hp);
        p[0xF1]=member_f1[s][a];
        if(duel.winner==0 || duel.winner==1)want_wl[row]=static_cast<int>(s)==duel.winner?0:1;
    }
    if(duel.winner==0 || duel.winner==1) {
        // local622 (sc::spare_loser): a loser not finished by a 필살 settles at 1 HP, so the original rolls no death or capture for it.
        // duel_manual_spare: army loser side | finished by a 필살 << 4 | spared << 5 | the winner's 필살 + 1 << 8, value loser HP |
        // winner HP << 8 | the winner's damage in the last 합 << 16
        const unsigned w=static_cast<unsigned>(duel.winner),l=w^1u;
        const s11::SideResult &ws=rounds[0].r.side[w];
        const int lhp=clamp_hp(duel.side[l].f[duel.side[l].active].hp),whp=clamp_hp(duel.side[w].f[duel.side[w].active].hp);
        const bool special=ws.special>=0 && ws.damage>0,spare=sc::spare_loser(lhp,whp,special);
        if(spare)target[row_of_side[l]]=1;
        log_event("duel_manual_spare",l|(special?1u<<4:0u)|(spare?1u<<5:0u)|((static_cast<unsigned>(ws.special+1)&0xFu)<<8),
                  static_cast<unsigned>(lhp)|(static_cast<unsigned>(whp)<<8)|((static_cast<unsigned>(ws.damage)&0xFFu)<<16),0);
    }
    // local624: raise, as for the bench: the engine starts at start_hp, so a fighter may end above the +0xF1 that 3747A0 starts
    // from; unraised, the HP check below would fail and the settled duel bail.
    const bool fault=!calc_pair(m,fin_person[0],fin_person[1],target[0],target[1],true);
    const unsigned f0=static_cast<unsigned char>(fin_person[0][0xF1]),f1=static_cast<unsigned char>(fin_person[1][0xF1]);
    const bool wl=fin[b0]==want_wl[0] && fin[b1]==want_wl[1];
    const bool hp=fin[b0+3]==force_target[0] && fin[b1+3]==force_target[1];
    const bool f1ok=static_cast<int>(f0)==force_target[0] && static_cast<int>(f1)==force_target[1];
    const bool changed=fin_person[0]!=arg_person[0] || fin_person[1]!=arg_person[1];
    log_event("duel_manual_settle",(wl?1u:0u)|(hp?2u:0u)|(f1ok?4u:0u)|(fault?0x10u:0u)|((force_hits&0xF)<<8)|((onehit_skips&0xF)<<12)|
                  ((static_cast<unsigned>(duel.winner)&0xF)<<16)|((static_cast<unsigned>(duel.end_reason)&0xF)<<20),
              (static_cast<unsigned>(fin[b0+3])&0xFF)|((static_cast<unsigned>(fin[b1+3])&0xFF)<<8)|((f0&0xFF)<<16)|((f1&0xFF)<<24),
              (fin[b0]&0xF)|((fin[b1]&0xF)<<4)|((fin[3]&0xFF)<<8)|((fin[0]&0xFF)<<16)|(changed?1u<<24:0u));
    if(fault || !wl || !hp || !f1ok || fin[2] || !force_hits)return false;
    blk[0]=fin[0];blk[1]=fin[1];blk[3]=fin[3];
    for(unsigned row=0;row<2;++row) {
        int *r=blk+sc::row_base(static_cast<int>(row));const int *f=fin+sc::row_base(static_cast<int>(row));
        r[0]=f[0];r[2]=f[2];r[3]=f[3];
    }
    final_ready=true;
    return true;
}

// ---- window (Layout, owner duel_multi; local305: built at the first hold, up to the scene end, released then) ----
static void __cdecl clicked_cb(void *,void *ctx) {InterlockedOr(&native_bits,1L<<static_cast<int>(reinterpret_cast<intptr_t>(ctx)));}
static Desc make_desc(int node,int type,int x,int y,int w,int h,int id=0,const wchar_t *text=nullptr) {
    gx[node]=x;gy[node]=y;gw[node]=w;gh[node]=h;
    Desc d{};d.type=type;d.x=x;d.y=y;d.w=w;d.h=h;d.id=id;d.text=text;d.minus1=-1;return d;
}
// local305: a 필살 the engine allows now (legal() on the duel as it stands: the strip's 필살 and the list's places; one offered never
// fails), any of them.
static bool special_ok(int c) {return sc::plan_special(c) && s11::legal(duel,static_cast<int>(player_side),s11::command_action(c));}
static bool any_special() {for(int c=s11::CmdSpecial1;c<=s11::CmdSpecial3;++c)if(special_ok(c))return true;return false;}
// local301 / local305 (user 「교대하는 무장을 선택할 수 있었으면 좋겠어」, 「교체는 1회로 제한하자」): the members a 교대 may bring in now —
// waiting members who already fought (state 1, the San11 rule) with HP left — none once the side's switch is used.
static int swap_cands(int out[3]) {
    out[0]=out[1]=out[2]=-1;
    if(!s11::swap_left(duel,static_cast<int>(player_side)))return 0;
    const s11::Side &me=duel.side[player_side];
    sc::SwapView v;
    v.count=me.count;v.active=me.active;
    for(int i=0;i<3;++i){v.hp[i]=me.f[i].hp;v.state[i]=me.f[i].state;}
    return sc::swap_candidates(v,out);
}
// The strip's 필살 / 교대 (duel_manual_script special_button / swap_button): one pressed during a 합 shows as pending.
static int spc_state() {return sc::special_button(any_special(),want_hold==sc::HoldSpecial?static_cast<int>(s11::CmdSpecial1):pend);}
static int swp_state() {
    int c[3];
    return sc::swap_button(s11::swap_left(duel,static_cast<int>(player_side)),swap_cands(c),want_hold==sc::HoldSwap?static_cast<int>(s11::CmdSwap):pend);
}
// local306 (「2A」, 「4A」): 퇴각 the engine allows now (Config::retreat, 투지 100), and the 교대 place's 퇴각 state
// (duel_manual_script retreat_button: 0 the 교대 plate, 1 on, 2 pending, 3 short of 투지).
static bool retreat_ok() {return s11::legal(duel,static_cast<int>(player_side),3);}
static int ret_state() {return sc::retreat_button(swp_state(),retreat_ok(),want_hold==sc::HoldRetreat?sc::kCmdRetreat:pend);}
// local625: the press itself decides (sc::press_plan): the command goes on the next 합 now; the list only refines it.
// Returns the choices (0: nothing the engine allows, the plan stays).
static int press_set(int which) {
    if(which==3) {if(!retreat_ok())return 0;pend=sc::kCmdRetreat;pend_who=-1;return 1;}
    if(which==1) {
        int n=0,first=-1;
        for(int k=0;k<5;++k){const int c=duel_digits::kListSpc[k];if(c>=0 && special_ok(c)){if(first<0 || c==pend)first=c;++n;}}
        if(n){pend=first;pend_who=-1;}
        return n;
    }
    int c[3];
    const int n=swap_cands(c);
    if(!n)return 0;
    int best=c[0];   // the engine's own pick (the most HP) until another member is chosen
    for(int j=1;j<n;++j)if(duel.side[player_side].f[c[j]].hp>duel.side[player_side].f[best].hp)best=c[j];
    if(pend==s11::CmdSwap)for(int j=0;j<n;++j)if(c[j]==pend_who)best=pend_who;
    pend=s11::CmdSwap;pend_who=best;
    return n;
}
// What the 합 about to play shows (sc::plan_view); in a join hold a plan that waits for the 합 after it is only lit on its button.
static int plan_now() {return join_hold && !auto_on && !sc::join_plays(pend,join_own)?0:sc::plan_view(pend,auto_on);}
static void plan_clear() {pend=pend_who=-1;want_hold=sc::HoldGap;list_open=0;pick=-1;}
static bool full_hold() {return holding && hold_kind!=sc::HoldGap;}
// This hold's list: 1 the 필살 list (a pending 필살 picked), 2 the 교대 members (a lone member, or the pending one, picked), 3 퇴각
// (picked when the engine allows it: the hold was opened for it).
static void open_list(int which) {
    list_open=which;pick=-1;pm_n=0;pm[0]=pm[1]=-1;
    if(which==3) {if(retreat_ok())pick=0;return;}
    if(which==1) {for(int k=0;k<5;++k)if(duel_digits::kListSpc[k]>=0 && duel_digits::kListSpc[k]==pend && special_ok(pend))pick=k;return;}
    int c[3];
    const int n=swap_cands(c);
    for(int j=0;j<n && pm_n<2;++j)pm[pm_n++]=c[j];
    if(pm_n==1)pick=0;
    for(int j=0;j<pm_n;++j)if(pend==s11::CmdSwap && pm[j]==pend_who)pick=j;
}
static void view_state() {   // every node's label (the plain window), visible and enabled
    const s11::Side &me=duel.side[player_side];
    const bool full=full_hold();
    const int spc=spc_state(),swp=swp_state(),ret=ret_state(),plan=plan_now();
    const wchar_t *const next=plan==5?L"자동":plan?kCmdName[pend]:act_name(cmd_act);
    // local298 (user 「투지 … 글자만 지워주고 노란색바로 하자」): the 투지 is the yellow bar under the HP bar (duel_digits); the text cells
    // come back only when that overlay is off for the process.
    // local306: the drawn window's status line as text (the plain window): the critical's charge, both guard timers
    wchar_t stat[64],part[24];
    const int guard=sc::guard_view(me.guard),foe=sc::guard_view(duel.side[player_side^1u].guard);
    stat[0]=0;   // rps: no stance critical charge
    if(guard>0){swprintf_s(part,L" · 견수 %d합",guard);wcsncat_s(stat,part,_TRUNCATE);}
    if(foe>0){swprintf_s(part,L" · 적 견수 %d합",foe);wcsncat_s(stat,part,_TRUNCATE);}
    if(duel_digits::broken()) {
        if(full)swprintf_s(label[NInfo],L"%d합 · 다음 %ls%ls",duel.round+1,next,stat);
        else swprintf_s(label[NInfo],L"다음 %ls%ls",next,stat);
        sc::morale_cells(me.morale,red_cost(),label[NGauge],64);
    }
    else {
        if(full)swprintf_s(label[NInfo],L"%d합",duel.round+1);
        else swprintf_s(label[NInfo],L" ");
        swprintf_s(label[NGauge],L"다음 %ls%ls",next,stat);
    }
    for(int i=0;i<sc::kActs;++i){const int n=NSt0+i;const bool on_now=i==cmd_act && !plan;swprintf_s(label[n],L"%ls%ls%ls",on_now?L"[":L"",act_name(i),on_now?L"]":L"");vis[n]=en[n]=true;}
    swprintf_s(label[NSpcBtn],L"%ls",spc==2?L"필살 (대기)":L"필살");vis[NSpcBtn]=true;en[NSpcBtn]=spc!=0;
    if(ret) {swprintf_s(label[NSwapBtn],L"%ls",ret==2?L"퇴각 (대기)":ret==3?L"퇴각 (투지 부족)":L"퇴각");vis[NSwapBtn]=true;en[NSwapBtn]=ret!=3;}
    else {
        swprintf_s(label[NSwapBtn],L"%ls",swp==2?L"교대 (대기)":swp==3?L"교대 사용함":swp==0?L"교대 (대기 무장 없음)":L"교대");
        vis[NSwapBtn]=true;en[NSwapBtn]=swp==1 || swp==2;
    }
    swprintf_s(label[NAutoBtn],L"%ls",auto_on?L"자동: 켬":L"자동: 끔");vis[NAutoBtn]=en[NAutoBtn]=true;
    swprintf_s(label[NOk],L"확정");vis[NOk]=en[NOk]=full;
    for(int k=0;k<6;++k) {
        const int n=NList+k;
        bool v=false,e=false;
        swprintf_s(label[n],L" ");
        if(full && list_open==1) {
            const int c=duel_digits::kListSpc[k];
            if(k==5)swprintf_s(label[n],L"돌아가기");
            else if(c>=0)swprintf_s(label[n],L"%ls%ls%ls",pick==k?L"[":L"",kCmdName[c],pick==k?L"]":L"");
            v=k==5 || c>=0;e=k==5 || (c>=0 && special_ok(c));
        }
        else if(full && list_open==3) {   // local306 the 퇴각 hold
            if(k==0){swprintf_s(label[n],L"%ls퇴각%ls",pick==0?L"[":L"",pick==0?L"]":L"");v=true;e=retreat_ok();}
            else if(k==5){swprintf_s(label[n],L"돌아가기");v=e=true;}
        }
        else if(full && list_open==2) {
            if(k<pm_n) {
                wchar_t who[40];name_of(member[player_side][pm[k]],who,40);
                swprintf_s(label[n],L"%ls%ls (체력 %d)%ls",pick==k?L"[":L"",who,me.f[pm[k]].hp,pick==k?L"]":L"");
                v=e=true;
            }
            else if(k==5){swprintf_s(label[n],L"돌아가기");v=e=true;}
        }
        vis[n]=v;en[n]=e;
    }
    vis[NInfo]=vis[NGauge]=true;en[NInfo]=en[NGauge]=false;
}
// ---- the window the mod draws (local299; local305 strip and list) ----
// duel_digits draws the window on Present (native_duel_digits.inl draw_window: the strip — four stances, 필살, 교대, 자동, 「확정」 in a
// full hold — and a full hold's list over it; strip_rect / list_rect) from the state publish_view sends. Clicks: this button window
// built at the same place (pane = duel_digits kWin*, the whole hold panel, never resized: a hold never rebuilds it) with every button
// inside its plate (kOvInsetX / Y in from the plate's torn edge: the plate is opaque there and the button never shows), blank labels, a
// disabled button hidden; the poll takes the whole plate (gx..gh), the native callback the button. The overlay drew nothing for
// kOvFrames focused frames and kOvMs after a show: the pane is hidden (the owner's release at the scene end frees it), ov_dead, and the
// plain button window is built for the rest of the scene; its build failed or a draw faulted (duel_digits flags for the process): the
// same, for the process.
static const int kOvInsetX=20,kOvInsetY=7;
static const unsigned kOvFrames=30,kOvMs=2000;
static LONG ov_draws;        // duel_digits window_draws at the show
static unsigned ov_wait;     // focused frames since the show without a drawn window
static ULONGLONG ov_since;   // the wait's start (again after the game lost the focus: Present may stop then)
static int pane_x=kPaneX,pane_y=kPaneY;
static void ov_rect(int n,int r[4]) {   // node n's plate in pane coordinates (NInfo / NGauge: a blank 4 x 4 text cell)
    namespace dd=duel_digits;
    if(n>=NSt0 && n<=NOk)dd::strip_rect(n-NSt0,r);
    else if(n>=NList && n<NList+6)dd::list_rect(n-NList,r);
    else {r[0]=r[1]=0;r[2]=r[3]=4;return;}
    r[0]-=dd::kWinX;r[1]-=dd::kWinY;
}
static void publish_view() {   // the drawn window's state (local305 WinView: the strip, a full hold's kind, list, pick and members)
    namespace dd=duel_digits;
    const s11::Side &me=duel.side[player_side];
    dd::NameSet ns{};   // local301: the player's members (names, HP) for the 교대 list
    for(int i=0;i<kMembers && i<3;++i){name_of(member[player_side][i],ns.name[i],dd::kNameCap);ns.hp[i]=i<me.count?me.f[i].hp:0;}
    dd::publish_names(ns);
    dd::WinView v;
    const bool full=full_hold();
    v.mode=full?hold_kind:0;v.list=full?list_open:0;v.next=full?duel.round+1:0;
    v.now=cmd_act;v.stance=cmd_act;v.plan=plan_now();v.spc=spc_state();v.swp=swp_state();v.autoplay=auto_on;v.ok=full;
    for(int k=0;k<5;++k)v.item[k]=v.list==1?dd::kListSpc[k]>=0 && special_ok(dd::kListSpc[k]):v.list==2?k<pm_n:v.list==3?k==0 && retreat_ok():false;
    // local306: 퇴각 on the 교대 place; the status line (the critical's charge, both guard timers)
    v.ret=ret_state();
    v.stat=true;v.crit=sc::kCritHidden;v.guard=sc::guard_view(me.guard);v.foe=sc::guard_view(duel.side[player_side^1u].guard);
    v.pick=v.list?pick:-1;
    for(int j=0;j<2;++j)v.member[j]=v.list==2 && j<pm_n?pm[j]:-1;
    dd::publish_window(dd::window_state(v));
}
static void push_locked() {   // labels, visibility and enable state to the controls (UI scope held by the caller)
    if(!ov_mode) {
        layout_client::ui_node_text(pane,NInfo,label[NInfo]);
        layout_client::ui_node_text(pane,NGauge,label[NGauge]);
    }
    for(int n=NSt0;n<NCount;++n) {
        if(!btn[n])continue;
        if(!ov_mode)layout_client::ui_text(btn[n],label[n]);
        layout_client::ui_show(btn[n],vis[n] && (en[n] || !ov_mode)?1:0);
        layout_client::ui_enable(btn[n],en[n]?1:0);
    }
    if(ov_mode)publish_view();
}
static void push_view() {
    view_state();
    if(!pane)return;
    layout_client::UiScope scope(dm::kOwner);
    if(scope.ok)push_locked();
}
static void owner_released() {   // duel_multi bar_release took every pane of the owner: window and caption come back when needed
    pane=nullptr;memset(btn,0,sizeof btn);ov_mode=false;duel_digits::publish_window(0);
    cap_pane=nullptr;
    if(cap_shown && GetTickCount64()<cap_until)cap_want=true;
    cap_shown=false;
}
// duel_manual_window_release: army why (1 hold end, 2 scene end, 3 build failed, 9 bail), value panes released (-1 no scope), hex block.
static void release_window(unsigned why) {
    if(!pane && !cap_pane)return;
    if(dm::bar_any()) {dm::bar_release(0x20|why);owner_released();cap_want=false;return;}   // owner-wide: takes ours too
    layout_client::UiScope scope(dm::kOwner);
    const int n=scope.ok?layout_client::ui_release(dm::kOwner,dm::ui_context()):-1;
    log_event("duel_manual_window_release",why,static_cast<unsigned>(n),blocks);
    owner_released();cap_want=false;
}
// At the scene end with a caption still due the window is only hidden (duel_manual_window_hide: army why, value ui_show result, hex
// block); a failed hide releases.
static void hide_window(unsigned why) {
    duel_digits::publish_window(0);
    if(!pane)return;
    int r=-1;
    {
        layout_client::UiScope scope(dm::kOwner);
        if(scope.ok)r=layout_client::ui_show(pane,0);
    }
    log_event("duel_manual_window_hide",why,static_cast<unsigned>(r),blocks);
    if(r<0)release_window(why);
}
// duel_manual_window: army 0 built / shown again | why << 4 (1 no UI scope, 3 window, 4 buttons, 5 activate, 6 show) | block << 8 |
// rebuild << 12 | reused << 16 | drawn window (click catcher) << 20, value pane flags +0x40, hex native clicks bound (bit per node).
static unsigned build_window() {
    layout_client::UiScope scope(dm::kOwner);
    unsigned why=0;
    const bool reused=pane!=nullptr;
    view_state();
    if(ov_mode || (!reused && !ov_dead && !duel_digits::broken() && !duel_digits::window_broken()))
        {ov_seen=false;ov_wait=0;ov_since=GetTickCount64();ov_draws=duel_digits::window_draws();}
    if(!scope.ok)why=1;
    else if(reused) {push_locked();if(layout_client::ui_show(pane,1)<0)why=6;}
    else {
        namespace dd=duel_digits;
        ov_mode=!ov_dead && !dd::broken() && !dd::window_broken();
        pane_x=ov_mode?dd::kWinX:kPaneX;pane_y=ov_mode?dd::kWinY:kPaneY;
        bind_mask=0;
        Desc d[NCount];
        if(ov_mode)for(int n=0;n<NCount;++n) {   // buttons inside their plates; the poll takes the whole plate
            int r[4];ov_rect(n,r);
            if(n<NSt0)d[n]=make_desc(n,1,r[0],r[1],r[2],r[3],0,L" ");
            else {d[n]=make_desc(n,2,r[0]+kOvInsetX,r[1]+kOvInsetY,r[2]-2*kOvInsetX,r[3]-2*kOvInsetY,kImageId);gx[n]=r[0];gy[n]=r[1];gw[n]=r[2];gh[n]=r[3];}
        }
        else {
            d[NInfo]=make_desc(NInfo,1,0,0,kPaneW,kTextH,0,L" ");
            d[NGauge]=make_desc(NGauge,1,0,kTextH,kPaneW,kTextH,0,L" ");
            for(int k=0;k<6;++k)d[NList+k]=make_desc(NList+k,2,(k/3)*(kColW+kGap),kListTop+(k%3)*(kBtnH+kGap),kColW,kBtnH,kImageId);
            for(int i=0;i<duel_digits::kStripPlaces;++i) {
                const int place=i>=duel_digits::kStripPlaces-1?9:i,row=place/2,col=place%2;   // the fallback pane keeps its two columns
                d[NSt0+i]=make_desc(NSt0+i,2,col*(kColW+kGap),kStripTop+row*(kBtnH+kGap),kColW,kBtnH,kImageId);
            }
        }
        pane=static_cast<Obj>(layout_client::ui_window(nullptr,pane_x,pane_y,ov_mode?dd::kWinW:kPaneW,ov_mode?dd::kWinH:kPaneH,d,NCount));
        if(!pane)why=3;
        else {
            for(int n=NSt0;n<NCount && !why;++n) {
                btn[n]=static_cast<Obj>(layout_client::ui_button(pane,n,3,0));
                if(!btn[n]){why=4;break;}
                if(layout_client::ui_click(btn[n],&clicked_cb,reinterpret_cast<void *>(static_cast<intptr_t>(n)))==0)bind_mask|=1u<<n;
            }
            if(!why) {
                push_locked();
                if(layout_client::ui_activate(pane)<0)why=5;
            }
        }
    }
    log_event("duel_manual_window",(why<<4)|((blocks&0xF)<<8)|((rebuilds&0xF)<<12)|(reused?1u<<16:0u)|(ov_mode?1u<<20:0u),pane?dword(pane,0x40):0u,bind_mask);
    if(why && pane) {
        const int n=scope.ok?layout_client::ui_release(dm::kOwner,dm::ui_context()):-1;
        log_event("duel_manual_window_release",3,static_cast<unsigned>(n),blocks);
        owner_released();
    }
    return why;
}
static unsigned build_guarded() {
    __try {return build_window();}
    __except(EXCEPTION_EXECUTE_HANDLER) {owner_released();log_event("duel_manual_exception",2,blocks,0);return 9;}
}
// ---- caption (one Layout text line under the original gauge: joins and specials) ----
static unsigned cap_tries;   // builds for the caption now due (a waiting-bar rebuild takes the pane away: built again, up to 3 times)
static void caption(const wchar_t *text,unsigned ms=kCaptionMs) {
    wcsncpy_s(cap_text,text,_TRUNCATE);
    cap_want=true;cap_until=GetTickCount64()+ms;cap_tries=0;
}
// local298 (user 「30합 종료 자막」): a duel the 합 cap (or San11's landed-hit limit) ended on HP says so as it ends: 「30합 종료 — 체력
// 우세로 ○○ 승」, equal HP 「… — 무승부」. Once per scene; the caption outlives the result state's start (end_sync only hides the window).
// local303 (user 「하얀 글씨 … 난입처럼 스티커화」): the sticker 「판정승!」 on the winner's half, 「무승부!」 in the middle (the medal shows
// the 합, the HUD the winner); the caption only without the sticker. duel_manual_end_sticker: army kind + 1 | place << 4 (0 left, 1
// right, 2 centre) | caption kept << 8, value end reason | winner << 8, hex round.
// local306: a retreat's end says so as a caption (its 「퇴각!」 sticker showed as the 합 started): 「○○ 퇴각 — △△ 승」, a draw
// (against a fighter at 1 HP: retreat_end) 「○○ 퇴각 — 무승부」. duel_manual_end_sticker army 0xE for it (no sticker).
static unsigned gauge_left_side(Obj m);
static void retreat_caption() {
    int s=-1;
    for(int i=0;i<2;++i)if(rounds[block_n>0?block_n-1:0].r.side[i].special==3)s=i;
    if(s<0)s=duel.winner==0?1:0;   // a skip played it: the loser retreated
    wchar_t text[128],name[40],other[40];
    const int a=duel.side[s].active,b=duel.side[1-s].active;
    name_of(a>=0 && a<kMembers?member[s][a]:nullptr,name,40);
    name_of(b>=0 && b<kMembers?member[1-s][b]:nullptr,other,40);
    if(duel.winner==1-s)swprintf_s(text,L"%ls 퇴각 — %ls 승",name,other);
    else swprintf_s(text,L"%ls 퇴각 — 무승부",name);
    log_event("duel_manual_end_sticker",0xE|(static_cast<unsigned>(s)<<4)|(1u<<8),static_cast<unsigned>(duel.end_reason)|((static_cast<unsigned>(duel.winner)&0xFF)<<8),
              static_cast<unsigned>(duel.round));
    caption(text,kEndCaptionMs);
}
// local312 (user 「낮은 확률로 … 최대 35합까지」): the 합 that reached the cap rolled an extension (s11 cfg.round_ext): the caption
// 「연장! 최대 N합」 as that 합 ends. local313 (user 「연장 스티커가 생겼다가 교대에 금방 대체된다는거야 연장은 조금 크기 작게해서 우하단에 계속
// 떠있게하자」, 「반듯한 네모 느낌으로」): the 「연장 +5합」 badge right above the skip buttons until the scene ends (duel_digits
// publish_badge); the centre 「연장!」 sticker (local312) only while the badge is not made. duel_manual_extend: army 1 badge / 2 the
// sticker / 0 caption only, value the new cap, hex engine round.
static void extend_note() {
    const bool overlay=!duel_digits::broken() && !ov_dead;
    const bool badge=overlay && duel_digits::badge_ready();
    const bool stick=!badge && overlay && duel_digits::sticker_ready(duel_digits::SExtend);
    if(badge)duel_digits::publish_badge();
    else if(stick)duel_digits::publish_sticker(-1,-1,duel_digits::SExtend);
    wchar_t text[64];swprintf_s(text,L"연장! 최대 %d합",duel.cfg.round_cap);
    caption(text,kEndCaptionMs);
    log_event("duel_manual_extend",badge?1u:stick?2u:0u,static_cast<unsigned>(duel.cfg.round_cap),static_cast<unsigned>(duel.round));
}
static void end_caption(Obj m) {
    if(!end_capped && duel.finished && duel.end_reason==s11::EndRetreat){end_capped=true;retreat_caption();return;}
    if(end_capped || !duel.finished || (duel.end_reason!=s11::EndRoundCap && duel.end_reason!=s11::EndHitLimit))return;
    end_capped=true;
    const bool won=duel.winner==0 || duel.winner==1;
    const int kind=won?duel_digits::SWin:duel_digits::SDraw;
    const unsigned place=won?(static_cast<unsigned>(duel.winner)==gauge_left_side(m)?0u:1u):2u;
    const bool stick=!duel_digits::broken() && !ov_dead && duel_digits::sticker_ready(kind);
    log_event("duel_manual_end_sticker",static_cast<unsigned>(kind+1)|(place<<4)|(stick?0u:1u<<8),static_cast<unsigned>(duel.end_reason)|((static_cast<unsigned>(duel.winner)&0xFF)<<8),
              static_cast<unsigned>(duel.round));
    if(stick) {
        duel_digits::publish_sticker(place==0?kind:-1,place==1?kind:-1,place==2?kind:-1);
        return;
    }
    wchar_t head[32],text[128],name[40];
    if(duel.end_reason==s11::EndRoundCap)swprintf_s(head,L"%d합 종료",duel.cfg.round_cap);
    else swprintf_s(head,L"%d타 종료",duel.cfg.hit_limit);
    if(duel.winner==0 || duel.winner==1) {
        const int a=duel.side[duel.winner].active;
        name_of(a>=0 && a<kMembers?member[duel.winner][a]:nullptr,name,40);
        swprintf_s(text,L"%ls — 체력 우세로 %ls 승",head,name);
    }
    else swprintf_s(text,L"%ls — 무승부",head);
    caption(text,kEndCaptionMs);
}
// Built or shown once the waiting bars settled (their rebuild releases every pane of the owner), hidden when due. duel_manual_caption:
// army why (0 shown, 1 no UI scope, 2 show, 3 window, 4 activate, 5 builds used up) | builds << 4 | reused << 8, value block, hex
// state.
static void caption_step(Obj m) {
    if(cap_want && !dm::bar_dirty) {
        cap_want=false;
        layout_client::UiScope scope(dm::kOwner);
        unsigned why=0;
        const bool reused=cap_pane!=nullptr;
        if(!scope.ok)why=1;
        else if(reused) {layout_client::ui_node_text(cap_pane,0,cap_text);if(layout_client::ui_show(cap_pane,1)<0)why=2;}
        else if(cap_tries<kCaptionTries) {
            ++cap_tries;++cap_builds;
            Desc d[1]={};
            d[0].type=1;d[0].w=kCapW;d[0].h=kCapH;d[0].text=L" ";d[0].minus1=-1;
            cap_pane=static_cast<Obj>(layout_client::ui_window(nullptr,kCapX,kCapY,kCapW,kCapH,d,1));
            if(!cap_pane)why=3;
            else {layout_client::ui_node_text(cap_pane,0,cap_text);if(layout_client::ui_activate(cap_pane)<0)why=4;}
        }
        else why=5;
        cap_shown=!why;
        log_event("duel_manual_caption",why|(cap_builds<<4)|(reused?1u<<8:0u),blocks,dword(m,0x4A0));
    }
    if(cap_shown && GetTickCount64()>=cap_until) {
        cap_shown=false;
        layout_client::UiScope scope(dm::kOwner);
        if(scope.ok && cap_pane)layout_client::ui_show(cap_pane,0);
    }
}
// ---- mouse poll (speed_buttons absolute_rect / cursor_ui) ----
static bool control_rect(Obj control,int &x,int &y,int &w,int &h) {
    if(!control)return false;
    w=static_cast<int>(dword(control,0x28));h=static_cast<int>(dword(control,0x2C));
    x=0;y=0;Obj c=control;
    for(unsigned depth=0;c && depth<30;++depth) {x+=static_cast<int>(dword(c,0x20));y+=static_cast<int>(dword(c,0x24));c=pointer(c,8);}
    return !c && w>0 && h>0 && w<1920 && h<1080;
}
static bool cursor_ui(int &x,int &y) {   // the cursor in the 1920x1080 UI space of the game window, only while it has the focus
    HWND fg=GetForegroundWindow();DWORD pid=0;
    if(!fg)return false;
    GetWindowThreadProcessId(fg,&pid);
    if(pid!=GetCurrentProcessId())return false;
    HWND w=GetActiveWindow();
    if(!w)w=fg;
    POINT pt;RECT rc;
    if(!GetCursorPos(&pt) || !ScreenToClient(w,&pt) || !GetClientRect(w,&rc))return false;
    const double cw=rc.right-rc.left,ch=rc.bottom-rc.top;
    if(cw<16 || ch<16)return false;
    const double scale=(std::min)(cw/1920.0,ch/1080.0),ox=(cw-1920.0*scale)/2,oy=(ch-1080.0*scale)/2;
    x=static_cast<int>((pt.x-ox)/scale);y=static_cast<int>((pt.y-oy)/scale);return true;
}
static bool live(int n) {return n>=NSt0 && n<NCount && vis[n] && en[n];}   // a button that takes a click now
static int node_at(int x,int y,unsigned &how) {   // how: 2 control rectangle, 3 descriptor geometry (the drawn window: its plate)
    for(int n=NSt0;n<NCount;++n) {
        if(!live(n))continue;
        int rx,ry,rw,rh;
        if(btn[n] && !ov_mode && control_rect(btn[n],rx,ry,rw,rh))how=2;
        else {rx=pane_x+gx[n];ry=pane_y+gy[n];rw=gw[n];rh=gh[n];how=3;}
        if(x>=rx && x<rx+rw && y>=ry && y<ry+rh)return n;
    }
    return -1;
}
static void poll_arm() {   // the plates under the cursor changed (a full hold, its list): a button already held down never counts as a press
    const bool swap=GetSystemMetrics(SM_SWAPBUTTON)!=0;
    was_down[0]=(GetAsyncKeyState(swap?VK_RBUTTON:VK_LBUTTON)&0x8000)!=0;was_down[1]=(GetAsyncKeyState(swap?VK_LBUTTON:VK_RBUTTON)&0x8000)!=0;
    press_node[0]=press_node[1]=-1;
}
static int poll(ULONGLONG now,unsigned &path) {   // a left release on the node the left button was pressed on
    const bool swap=GetSystemMetrics(SM_SWAPBUTTON)!=0;
    const bool down[2]={(GetAsyncKeyState(swap?VK_RBUTTON:VK_LBUTTON)&0x8000)!=0,(GetAsyncKeyState(swap?VK_LBUTTON:VK_RBUTTON)&0x8000)!=0};
    int x=0,y=0;
    const bool cur=cursor_ui(x,y);
    int hit=-1;
    for(unsigned b=0;b<2;++b) {
        unsigned how=0;
        if(down[b] && !was_down[b])press_node[b]=cur?node_at(x,y,how):-1;
        else if(!down[b] && was_down[b]) {
            const int n=cur?node_at(x,y,how):-1;
            if(b==0 && n>=0 && n==press_node[b] && hit<0 && now-last_ms[n]>=kClickGapMs){hit=n;path=how;last_ms[n]=now;++polls;}
            press_node[b]=-1;
        }
        was_down[b]=down[b];
    }
    return hit;
}
static int take_click(unsigned &path) {   // path 1 native callback, 2 / 3 poll
    const ULONGLONG now=GetTickCount64();
    const LONG bits=InterlockedExchange(&native_bits,0);
    for(int n=NSt0;n<NCount;++n)
        if(bits&(1L<<n)) {
            if(!live(n) || now-last_ms[n]<kClickGapMs)continue;
            last_ms[n]=now;path=1;++natives;
            return n;
        }
    return poll(now,path);
}
// Every held frame while the drawn window is up. duel_manual_ovwin: army 1 the overlay drew it (once a show) | 2 nothing drawn (kOvFrames
// focused frames and kOvMs) | 3 its build failed | 4 the overlay faulted, value focused held frames since the show, hex block. 2-4: the
// plain button window.
static void ov_check() {
    if(!ov_mode || !pane)return;
    const bool built_bad=duel_digits::window_broken(),draw_bad=duel_digits::broken();
    if(!built_bad && !draw_bad) {
        if(ov_seen)return;
        if(duel_digits::window_draws()!=ov_draws){ov_seen=true;log_event("duel_manual_ovwin",1,ov_wait,blocks);return;}
        const ULONGLONG now=GetTickCount64();
        HWND fg=GetForegroundWindow();DWORD pid=0;
        if(fg)GetWindowThreadProcessId(fg,&pid);
        if(!fg || pid!=GetCurrentProcessId()){ov_since=now;return;}   // alt-tab / minimised: the wait starts again on the way back
        if(++ov_wait<kOvFrames || now-ov_since<kOvMs)return;
    }
    log_event("duel_manual_ovwin",built_bad?3u:draw_bad?4u:2u,ov_wait,blocks);
    ov_dead=true;
    {
        layout_client::UiScope scope(dm::kOwner);
        if(scope.ok)layout_client::ui_show(pane,0);
    }
    pane=nullptr;memset(btn,0,sizeof btn);ov_mode=false;duel_digits::publish_window(0);
    poll_arm();
    build_guarded();
}

// ---- hold ride (local298) ----
static float wrap_pi(float a) {while(a>kPi)a-=2.0f*kPi;while(a<-kPi)a+=2.0f*kPi;return a;}
static void dir_of(float h,float &x,float &z) {x=std::sin(h);z=std::cos(h);}   // 37D930: x += sin(+0xF0) * step, z += cos(+0xF0) * step
// Both seats from the pair's middle and heading (n(h) = (cos h, -sin h), the turn direction of a rising heading). Display only:
// position, the 37D930 target +0xE0 on it, facing +0xF0.
static void place_pair(Obj m,float cx,float cz,float h) {
    float fx,fz;dir_of(h,fx,fz);
    const float lx=fz,lz=-fx;
    for(unsigned s=0;s<2;++s) {
        Obj x=seat(m,s);
        const float px=cx+off_f[s]*fx+off_l[s]*lx,pz=cz+off_f[s]*fz+off_l[s]*lz;
        dm::flt(x,0xC0)=px;dm::flt(x,0xC8)=pz;dm::flt(x,0xE0)=px;dm::flt(x,0xE8)=pz;dm::flt(x,0xF0)=h+off_dh[s];
    }
}
static float frame_dt() {   // seconds since the last hold frame (1/60 after a pause or on the first frame, at most 0.05)
    LARGE_INTEGER now;QueryPerformanceCounter(&now);
    if(!qpc_freq.QuadPart)QueryPerformanceFrequency(&qpc_freq);
    float dt=1.0f/60.0f;
    if(qpc_last.QuadPart && qpc_freq.QuadPart)dt=static_cast<float>(static_cast<double>(now.QuadPart-qpc_last.QuadPart)/static_cast<double>(qpc_freq.QuadPart));
    qpc_last=now;
    if(dt<0.0f || dt>0.25f)dt=1.0f/60.0f;
    else if(dt>0.05f)dt=0.05f;
    return dt;
}
// The stage camera +0x518 (375D60's stage): vt+0x80 / +0x88 read the eye / rotation (x, y, z, w), vt+0x68 / +0x70 set them, vt+0x418
// applies (the calls 37D2C0 makes for a clip, duel_multi zoom_step's precedent).
static Obj stage_camera(Obj &st) {st=dm::stage_obj();Obj c=st?pointer(st,0x518):nullptr;return c && pointer(c,0)?c:nullptr;}
static void cam_get(Obj c,float e[4],float q[4]) {
    dm::zoom_vslot<void *(__fastcall *)(Obj,float *)>(c,0x80)(c,e);
    dm::zoom_vslot<void *(__fastcall *)(Obj,float *)>(c,0x88)(c,q);
}
static void cam_set(Obj st,Obj c,float e[4],float q[4]) {
    dm::zoom_vslot<void *(__fastcall *)(Obj,float *)>(c,0x68)(c,e);
    dm::zoom_vslot<void *(__fastcall *)(Obj,float *)>(c,0x70)(c,q);
    dm::zoom_vslot<void *(__fastcall *)(Obj,Obj)>(c,0x418)(c,pointer(st,0x510));
}
// A fault of the rotation getter / setter turns the side camera off for the scene (the pair then gallops in place) instead of ending
// the relay. duel_manual_cam army 9: value 1 get / 2 set, hex frames.
static bool cam_get_safe(Obj c,float e[4],float q[4]) {
    __try {cam_get(c,e,q);return true;}
    __except(EXCEPTION_EXECUTE_HANDLER) {cam_dead=true;log_event("duel_manual_cam",9,1,hold_frames);return false;}
}
static bool cam_set_safe(Obj st,Obj c,float e[4],float q[4]) {
    __try {cam_set(st,c,e,q);return true;}
    __except(EXCEPTION_EXECUTE_HANDLER) {cam_dead=true;log_event("duel_manual_cam",9,2,hold_frames);return false;}
}
static bool cam_eye_safe(Obj st,Obj c,float e[4]) {   // the eye alone (the pull-back writes no rotation)
    __try {
        dm::zoom_vslot<void *(__fastcall *)(Obj,float *)>(c,0x68)(c,e);
        dm::zoom_vslot<void *(__fastcall *)(Obj,Obj)>(c,0x418)(c,pointer(st,0x510));
        return true;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {cam_dead=true;log_event("duel_manual_cam",9,3,hold_frames);return false;}
}
struct V3 {float x,y,z;};
static V3 vadd(V3 a,V3 b) {return V3{a.x+b.x,a.y+b.y,a.z+b.z};}
static V3 vsub(V3 a,V3 b) {return V3{a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 vmul(V3 a,float s) {return V3{a.x*s,a.y*s,a.z*s};}
static float vdot(V3 a,V3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
static V3 vcross(V3 a,V3 b) {return V3{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static bool vunit(V3 &a) {const float n=std::sqrt(vdot(a,a));if(!(n>1e-6f) || n!=n)return false;a=vmul(a,1.0f/n);return true;}
static unsigned enc_dot(float d) {return static_cast<unsigned>(static_cast<int>((d<-1.0f?-1.0f:d>1.0f?1.0f:d)*1000.0f)+1000)&0xFFFF;}
static unsigned enc_i16(float v) {const float c=v<-32768.0f?-32768.0f:v>32767.0f?32767.0f:v;return static_cast<unsigned>(static_cast<int>(c)+32768)&0xFFFF;}
static unsigned enc_u4(float d) {return static_cast<unsigned>(static_cast<int>((d<-1.0f?-1.0f:d>1.0f?1.0f:d)*10000.0f)+10000)&0xFFFF;}
static unsigned enc_u16(float v) {return v>0.0f?(v<65535.0f?static_cast<unsigned>(v):65535u):0u;}
// duel_manual_qraw (up to kQrawLogs a run): army kind (0 the getter's rotation with the block it matched at the hold decision, 1 a
// rotation we wrote that read back off, with the block read back in the same tick) | result << 4 (side_verify's, 0xF for kind 0) | log
// number << 8, value q.x | q.y << 16, hex q.z | q.w << 16. duel_manual_qraw2 (right after): army forward x | y << 16, value forward z
// | up x << 16, hex up y | up z << 16 (the block's, unit length). Every number * 10000 + 10000.
static const unsigned kQrawLogs=48;
static void qraw_log(unsigned kind,unsigned result,const float q[4],const float f[3],const float u[3]) {
    if(qraw_logs>=kQrawLogs)return;
    ++qraw_logs;
    float F[3]={f[0],f[1],f[2]},U[3]={u[0],u[1],u[2]};
    sc::cam_unit(F,3);sc::cam_unit(U,3);
    log_event("duel_manual_qraw",kind|((result&0xF)<<4)|((qraw_logs&0xFF)<<8),enc_u4(q[0])|(enc_u4(q[1])<<16),enc_u4(q[2])|(enc_u4(q[3])<<16));
    log_event("duel_manual_qraw2",enc_u4(F[0])|(enc_u4(F[1])<<16),enc_u4(F[2])|(enc_u4(U[0])<<16),enc_u4(U[1])|(enc_u4(U[2])<<16));
}
// The model the side camera frames (the rehearsal's boxes): per side the duelist on its seat at the ride start (local307: the original
// seats; the player's on the camera side) and the extras on stage at duel_multi's clock spots (out from their duelist, away from the
// other one), each rider a box of the horse and rider (forward -155..210, side -40..40, height 0..295 over the ground).
static unsigned model_points(V3 P,V3 f,V3 cs,float g,V3 *pts,unsigned &riders_p,unsigned &riders_e) {
    unsigned n=0;riders_p=riders_e=1;
    unsigned on_stage[2]={1u,1u};   // local452: the formation on stage (duel_multi's spots)
    for(unsigned r=0;r<2;++r)for(unsigned s=0;s<2;++s)if(dm::rider_on_stage(r,s))++on_stage[s];
    for(unsigned s=0;s<2;++s) {
        const bool mine=s==player_side;
        const float u0=off0_f[s],v0=-cam_side*off0_l[s];   // the seat along the travel / towards the camera (cs = -cam_side * left)
        const float sign=v0>0.0f?1.0f:v0<0.0f?-1.0f:mine?1.0f:-1.0f;
        for(unsigned r=0;r<3;++r) {
            if(r && !dm::rider_on_stage(r-1,s))continue;
            if(r)++(mine?riders_p:riders_e);
            const sc::FormSpot fs=r?sc::form_spot(on_stage[player_side],on_stage[player_side^1u],!mine,r==2u && !dm::rider_on_stage(0,s)?0u:r-1):sc::FormSpot{0.0f,0.0f};
            const float rear=-fs.ahead,out=fs.out;   // local452 (duel_multi's spots)
            const float u=u0-rear,v=v0+sign*out;
            for(float du:{-155.0f,210.0f})for(float dv:{-40.0f,40.0f})for(float y:{0.0f,295.0f}) {
                V3 p=vadd(vadd(P,vmul(f,u+du)),vmul(cs,v+dv));p.y=g+y;pts[n++]=p;
            }
        }
    }
    return n;
}
static void side_axes(V3 f,V3 cs,V3 &o,V3 &d,V3 &rs,V3 &up) {   // eye direction o (target to eye), view d, screen right / up
    o=vadd(vmul(vadd(vmul(f,std::cos(kCamAzim)),vmul(cs,std::sin(kCamAzim))),std::cos(kCamPitch)),V3{0.0f,std::sin(kCamPitch),0.0f});
    d=vmul(o,-1.0f);
    V3 rg=vcross(d,V3{0.0f,1.0f,0.0f});vunit(rg);
    rs=vmul(rg,cam_rside);up=vcross(rg,d);vunit(up);
}
static float rect_top(unsigned riders_p,unsigned riders_e) {return riders_p>1 || riders_e>1?kRectTopBars:kRectTop;}
// The side camera's aim at the hold distance D (local303: fixed kHoldDist 2500; local301 3500, user 「지금멀리하는 수치의
// 45%정도」): the rehearsal's aim correction (30 rounds: move the aim by the riders' box offset from the free rectangle's centre)
// with this run's projection scales; the distance is never changed. out: aim forward, camera side, height over the ground. False: a
// rider came behind the eye (the riders' middle is the aim then).
static bool side_aim(float g,float D,float out[3],unsigned &riders_p,unsigned &riders_e) {
    float fx,fz;dir_of(ph0,fx,fz);
    const V3 f{fx,0.0f,fz},cs{-cam_side*fz,0.0f,cam_side*fx},P{pc_x,0.0f,pc_z};
    V3 o,d,rs,up;side_axes(f,cs,o,d,rs,up);
    V3 pts[48];
    const unsigned n=model_points(P,f,cs,g,pts,riders_p,riders_e);
    V3 T{0.0f,0.0f,0.0f};
    for(unsigned i=0;i<n;++i)T=vadd(T,pts[i]);
    T=vmul(T,1.0f/static_cast<float>(n));T.y=g+kChest;
    const V3 T0=T;
    const float y0=rect_top(riders_p,riders_e),cx=(kRectLeft+kRectRight)*0.5f,cy=(y0+kRectBottom)*0.5f,sx=960.0f*cam_xs,sy=540.0f*cam_ys;
    bool good=true;
    for(int it=0;it<30 && good;++it) {
        const V3 E=vadd(T,vmul(o,D));
        float b[4]={1e9f,1e9f,-1e9f,-1e9f};
        for(unsigned i=0;i<n;++i) {
            const V3 q=vsub(pts[i],E);const float z=vdot(q,d);
            if(z<5.0f){good=false;break;}
            const float px=960.0f+sx*vdot(q,rs)/z,py=540.0f-sy*vdot(q,up)/z;
            if(px<b[0])b[0]=px;if(py<b[1])b[1]=py;if(px>b[2])b[2]=px;if(py>b[3])b[3]=py;
        }
        if(good)T=vadd(T,vadd(vmul(rs,((b[0]+b[2])*0.5f-cx)/sx*D),vmul(up,-((b[1]+b[3])*0.5f-cy)/sy*D)));
    }
    if(!good)T=T0;
    const V3 rel=vsub(T,P);
    out[0]=vdot(rel,f);out[1]=vdot(rel,cs);out[2]=T.y-g;
    for(int i=0;i<3;++i)if(out[i]!=out[i]){const V3 r0=vsub(T0,P);out[0]=vdot(r0,f);out[1]=vdot(r0,cs);out[2]=kChest;return false;}
    return good;
}
// The pair back on its hold-start heading and offsets about its middle now: the release cut, a skip, a bail, a stopped follow ride.
// local465 (user 16:56 「합겨룰떄도 원을돌게」): the release cut keeps the circle's heading (keep_turn, combat camera on) so the rounds ride
// on from where and how the hold left the pair (cc_flow turns state 9's re-seat onto it).
static void pair_home(Obj m,bool keep_turn=false) {
    memcpy(off_f,hs_f,sizeof off_f);memcpy(off_l,hs_l,sizeof off_l);memcpy(off_dh,hs_dh,sizeof off_dh);
    const float h=keep_turn?ph:hs_h;
    ph=ph0=h;place_pair(m,pc_x,pc_z,h);
}
// The ride's first frame: the original seats and heading (local307; local298-306 turned the pair around here when the player sat on
// the far side). With our side camera the camera goes to the player's side (cam_side: the player's duelist nearest the camera; flipped
// = not the side cam_rside gave); the follow camera keeps the original rotation. duel_manual_seats (local307, up to kSeatLogs a
// scene): army hold kind | heading forced << 4 | side camera << 5 | camera side + 1 << 8 | moved << 10, value seat forward side 0 +
// 32768 | side 1 << 16, hex seat left side 0 + 32768 | side 1 << 16 (the pair's frame at the hold start).
// local307 (user 「A 뒤에서 출발」): a gap starts behind the original seats by the ride still ahead (kRideSpeed * the gap's time left)
// so the pair rides straight into the seats as the gap ends. Moved at the camera decision (this hold's cut: our side camera or the
// follow camera takes over here, where local298-306 turned the pair around), before its ground and aim are read; once a hold.
// local308: the installer's short gap; local312 「없음」 0 (a gap kept for a join's hold ends on its first poll)
static unsigned gap_len() {return sc::gap_none(mod_features.duel_relay_gap)?0u:sc::gap_ms(mod_features.duel_relay_gap);}
static void gap_start() {
    if(gap_shifted)return;
    gap_shifted=true;
    if(hold_kind!=sc::HoldGap)return;
    const ULONGLONG used=GetTickCount64()-hold_start;
    const unsigned len=gap_len();
    gap_left_ms=used<len?static_cast<unsigned>(len-used):0;
    if(mod_features.duel_relay_cam)return;   // local457 flow: the gap rides on from where the pair is (cc_flow), no start behind the seats
    const float left=static_cast<float>(gap_left_ms)*0.001f;
    float fx,fz;dir_of(hs_h,fx,fz);
    pc_x=hs_cx-fx*kRideSpeed*left;pc_z=hs_cz-fz*kRideSpeed*left;
}
static void ride_begin(bool side) {
    gap_start();
    const float l=hs_l[player_side],base=cam_rside!=0.0f?cam_rside:1.0f;
    cam_side=side && l!=0.0f?(l>0.0f?-1.0f:1.0f):base;
    flipped=side && cam_side!=base;
    ph0=ph=hs_h;
    for(unsigned s=0;s<2;++s) {
        off0_f[s]=hs_f[s];off0_l[s]=hs_l[s];off0_dh[s]=heading_forced?0.0f:hs_dh[s];
        off_f[s]=off0_f[s];off_l[s]=off0_l[s];off_dh[s]=off0_dh[s];
    }
    ride_t=0.0f;
    if(seat_logs<kSeatLogs) {
        ++seat_logs;
        log_event("duel_manual_seats",(static_cast<unsigned>(hold_kind)&0xF)|(heading_forced?1u<<4:0u)|(side?1u<<5:0u)|(static_cast<unsigned>(cam_side+1.0f)<<8)|(flipped?1u<<10:0u),
                  enc_i16(hs_f[0])|(enc_i16(hs_f[1])<<16),enc_i16(hs_l[0])|(enc_i16(hs_l[1])<<16));
    }
}
// The side camera failed (camera fault, eye not taken, rotation read back off, no block): the original view back, then the follow
// camera from where the pair rides now (the ride goes on). The original view is the absolute rotation of the forward / up its block
// showed at the decision: the getter's rotation is not that view (written back it gives a level look). Only when a written rotation
// read back off (why 6: the absolute model failed this run) does the getter's rotation go back as local299 did.
static void side_off(Obj m,unsigned why) {
    (void)m;
    Obj st=nullptr,cam=stage_camera(st);
    if(cam && orig_ok && !cam_dead) {
        alignas(16) float q[4],e[4];memcpy(e,orig_eye,sizeof e);
        if(why!=6 && dec_ok && sc::cam_abs(dec_f,dec_u,q))cam_set_safe(st,cam,e,q);
        else cam_set_safe(st,cam,e,orig_q);
    }
    if(dec_ok){memcpy(fol_f,dec_f,sizeof fol_f);fol_f_ok=true;}
    side_mode=kModeFollow;verify_due=false;
    log_event("duel_manual_side",kModeFollow|(why<<4),hold_frames,0);
}
// duel_manual_side: army mode (1 our side camera, 2 the follow camera: the original rotation, the eye following the pair, 3 in place:
// the follow camera lost the pair, which is back at its hold-start place galloping in place) | why << 4 (mode 1: 1 the aim fell back
// to the riders' middle; mode 2: 1 no block of this camera within kQuatTries, 3 no ground, 4 camera fault, 5 eye not applied (hex 1:
// the follow camera's, no eye writes for the run), 6 a written rotation read back off (no rotation writes for the run), 7 no block to
// read back, 9 rotation writes off for the run; mode 3: 8) | turned around << 8 | riders player << 12 | riders enemy << 14 | screen-right sign + 1 << 16, value distance | aim
// height over the ground << 16, hex aim forward + 32768 | camera side + 32768 << 16 (mode 1).
// duel_manual_dist (once a hold): army 1 measured now (the scene's first hold) / 2 the scene's measure kept / 3 none (no block in
// time) / 4 a gap became a full hold or a join hold began (hex: side mode) | hold kind << 4 (local305) | riders on stage << 8, value the original's eye-to-pair distance | distance used << 16, hex block /
// getter eye gap.
static unsigned riders_now() {
    unsigned n=2;
    for(unsigned r=0;r<2;++r)for(unsigned s=0;s<2;++s)if(dm::rider_on_stage(r,s))++n;
    return n;
}
static void dist_set(unsigned kind,unsigned gap) {   // local305: a gap's kGapDist, a full hold's kHoldDist (duel_manual_script flow_distance)
    hold_D=sc::flow_distance(hold_kind);
    log_event("duel_manual_dist",kind|((static_cast<unsigned>(hold_kind)&7)<<4)|((riders_now()&0xF)<<8),enc_u16(orig_measured?orig_dist:0.0f)|(enc_u16(hold_D)<<16),gap);
}
static bool try_side(Obj m) {   // true = decided, false = try again next frame
    Obj st=nullptr,cam=stage_camera(st);
    if(cam_dead){ride_begin(false);dist_set(3,0);side_mode=kModeFollow;log_event("duel_manual_side",kModeFollow|(4u<<4),hold_frames,0);return true;}
    if(!cam)return false;
    if(!cam_get_safe(cam,orig_eye,orig_q)){ride_begin(false);dist_set(3,0);side_mode=kModeFollow;log_event("duel_manual_side",kModeFollow|(4u<<4),hold_frames,0);return true;}
    orig_ok=true;
    float c[80];unsigned vt=0;
    if(dm::read_cam(c,vt))return false;
    const float gap=dm::zoom_dist(c,orig_eye);
    if(gap>=kEyeSame)return false;   // wait for a frame whose block is this camera (the original applied what the getter holds)
    V3 R{c[60],c[64],c[68]},U{c[61],c[65],c[69]},F{c[63],c[67],c[71]};
    const float xs=std::sqrt(vdot(R,R)),ys=std::sqrt(vdot(U,U));
    if(!(vunit(R) && vunit(U) && vunit(F) && xs>0.1f && ys>0.1f))return false;
    {   // projection scales and the screen-right sign (constant for the run)
        V3 h=vcross(F,V3{0.0f,1.0f,0.0f});
        if(vunit(h)) {
            const float hand=vdot(R,h);
            if(hand>0.5f || hand<-0.5f){cam_rside=hand>0.0f?1.0f:-1.0f;cam_xs=xs;cam_ys=ys;}
        }
    }
    if(cam_rside==0.0f)return false;
    fol_f[0]=F.x;fol_f[1]=F.y;fol_f[2]=F.z;fol_f_ok=true;
    dec_f[0]=F.x;dec_f[1]=F.y;dec_f[2]=F.z;dec_u[0]=U.x;dec_u[1]=U.y;dec_u[2]=U.z;dec_ok=true;   // the original view (side_off)
    {const float f3[3]={F.x,F.y,F.z},u3[3]={U.x,U.y,U.z};qraw_log(0,0xF,orig_q,f3,u3);}
    unsigned kind=2;
    if(!orig_measured) {   // the scene's first hold: the original eye to the pair's middle at chest height
        Obj a=seat(m,0),b=seat(m,1);
        const V3 C{pc_x,(dm::flt(a,0xC4)+dm::flt(b,0xC4))*0.5f+kChest,pc_z},de=vsub(V3{orig_eye[0],orig_eye[1],orig_eye[2]},C);
        orig_dist=std::sqrt(vdot(de,de));orig_measured=true;kind=1;
    }
    dist_set(kind,static_cast<unsigned>(gap));
    gap_start();   // local307: the gap's start (the original eye distance above was measured on the seats)
    bool ok=false;
    const float g=dm::ground_at(m,pc_x,pc_z,ok);
    if(!ok || abs_dead) {   // no side camera: the original rotation follows the pair
        if(!ok)++ground_misses;
        ride_begin(false);side_mode=kModeFollow;
        log_event("duel_manual_side",kModeFollow|((ok?9u:3u)<<4)|(static_cast<unsigned>(cam_rside+1.0f)<<16),enc_u16(hold_D),0);
        return true;
    }
    ground_last=g;
    ride_begin(true);
    float aim[3];unsigned rp=1,re=1;
    const bool aimed=side_aim(g,hold_D,aim,rp,re);
    cam_uT=aim[0];cam_vT=aim[1];cam_yT=aim[2];cam_D=hold_D;
    side_mode=kModeSide;verify_due=true;
    place_pair(m,pc_x,pc_z,ph);
    log_event("duel_manual_side",kModeSide|(aimed?0u:1u<<4)|(flipped?1u<<8:0u)|((rp&3)<<12)|((re&3)<<14)|(static_cast<unsigned>(cam_rside+1.0f)<<16),
              enc_u16(cam_D)|(enc_u16(cam_yT)<<16),enc_i16(cam_uT)|(enc_i16(cam_vT)<<16));
    return true;
}
// A gap hold became a full one or a join hold began (local305): the full hold's distance from this frame; our side camera's aim is
// worked out again for it from where the pair rides now (no new camera decision: the ride goes on). A camera not decided yet reads the
// kind itself (dist_set).
static void hold_refocus() {
    if(side_wait)return;
    hold_D=sc::flow_distance(hold_kind);
    if(side_mode==kModeSide) {
        float aim[3];unsigned rp=1,re=1;
        side_aim(ground_last,hold_D,aim,rp,re);
        cam_uT=aim[0];cam_vT=aim[1];cam_yT=aim[2];cam_D=hold_D;
    }
    log_event("duel_manual_dist",4|((static_cast<unsigned>(hold_kind)&7)<<4)|((riders_now()&0xF)<<8),enc_u16(orig_measured?orig_dist:0.0f)|(enc_u16(hold_D)<<16),side_mode);
}
// The first write of a hold read back in the same tick (the apply rewrites the block): 0 good, 1 no block, 2 the eye is not ours, 3
// forward or up off, 4 the boxes outside the free rectangle (+- kRectSlack; logged and kept: the distance is the user's 1.8x).
// duel_manual_cam: army result | side mode << 4 | 1 << 8 (absolute rotation), value forward dot * 1000 + 1000 | up dot << 16, hex eye
// gap | box count << 16. duel_manual_camf: army side mode, value box left | right << 16, hex top | bottom << 16 (pixels + 32768).
// duel_manual_camg: value ground at the middle + 32768 | eye over its ground + 32768 << 16, hex xs * 1000 | ys * 1000 << 16.
static unsigned side_verify(V3 E,V3 F,float g,float ge,const float q[4]) {
    float c[80];unsigned vt=0;
    if(dm::read_cam(c,vt)){log_event("duel_manual_cam",1|(side_mode<<4)|(1u<<8),0,vt&0xFFFF);return 1;}
    const float fb[3]={c[63],c[67],c[71]},ub[3]={c[61],c[65],c[69]};
    const float e3[3]={E.x,E.y,E.z},gap=dm::zoom_dist(c,e3);
    V3 Fb{c[63],c[67],c[71]},Ub{c[61],c[65],c[69]},Ue=vsub(V3{0.0f,1.0f,0.0f},vmul(F,F.y));
    const bool axes=vunit(Fb) && vunit(Ub) && vunit(Ue);
    const float df=axes?vdot(Fb,F):-1.0f,du=axes?vdot(Ub,Ue):-1.0f;
    float fx,fz;dir_of(ph,fx,fz);
    const V3 f{fx,0.0f,fz},cs{-cam_side*fz,0.0f,cam_side*fx};
    V3 pts[48];unsigned rp=1,re=1;
    const unsigned n=model_points(V3{pc_x,0.0f,pc_z},f,cs,g,pts,rp,re);
    float b[4]={1e9f,1e9f,-1e9f,-1e9f};bool behind=false;
    for(unsigned i=0;i<n;++i) {
        const dm::ZoomClip k=dm::zoom_clip(c,pts[i].x,pts[i].y,pts[i].z);
        if(k.w<1.0f){behind=true;continue;}
        const float px=960.0f+960.0f*k.x/k.w,py=540.0f-540.0f*k.y/k.w;
        if(px<b[0])b[0]=px;if(py<b[1])b[1]=py;if(px>b[2])b[2]=px;if(py>b[3])b[3]=py;
    }
    const float y0=rect_top(rp,re);
    const bool framed=!behind && b[0]>=kRectLeft-kRectSlack && b[2]<=kRectRight+kRectSlack && b[1]>=y0-kRectSlack && b[3]<=kRectBottom+kRectSlack;
    const unsigned r=gap>=kEyeApplied?2u:!(df>kQuatFwd && du>kQuatUp)?3u:framed?0u:4u;
    log_event("duel_manual_cam",r|(side_mode<<4)|(1u<<8),enc_dot(df)|(enc_dot(du)<<16),enc_u16(gap)|((n&0xFFFF)<<16));
    log_event("duel_manual_camf",side_mode,enc_i16(b[0])|(enc_i16(b[2])<<16),enc_i16(b[1])|(enc_i16(b[3])<<16));
    log_event("duel_manual_camg",0,enc_i16(g)|(enc_i16(E.y-ge)<<16),(static_cast<unsigned>(cam_xs*1000.0f)&0xFFFF)|((static_cast<unsigned>(cam_ys*1000.0f)&0xFFFF)<<16));
    if(r==2 || r==3)qraw_log(1,r,q,fb,ub);
    return r;
}
// The side camera this frame: aim T on the pair's frame, eye from T along the fixed direction (kCamAzim off the travel towards the
// camera side, kCamPitch down) at the hold distance, never under the ground at the eye + kEyeClear; the absolute rotation of that
// view (duel_manual_script.h cam_abs). The hold's first write is read back in the same tick.
static bool side_camera(Obj m,Obj st,Obj cam) {
    float fx,fz;dir_of(ph,fx,fz);
    const V3 f{fx,0.0f,fz},cs{-cam_side*fz,0.0f,cam_side*fx};
    bool ok=false;float g=dm::ground_at(m,pc_x,pc_z,ok);
    if(ok)ground_last=g;else{g=ground_last;++ground_misses;}
    V3 o,d,rs,up;side_axes(f,cs,o,d,rs,up);
    V3 T=vadd(vadd(V3{pc_x,0.0f,pc_z},vmul(f,cam_uT)),vmul(cs,cam_vT));T.y=g+cam_yT;
    V3 E=vadd(T,vmul(o,cam_D));
    bool eok=false;const float ge=dm::ground_at(m,E.x,E.z,eok);
    if(eok && E.y<ge+kEyeClear){E.y=ge+kEyeClear;++eye_clamps;}
    V3 F=vsub(T,E);
    if(!vunit(F))return false;
    const V3 U=vsub(V3{0.0f,1.0f,0.0f},vmul(F,F.y));
    const float f3[3]={F.x,F.y,F.z},u3[3]={U.x,U.y,U.z};
    alignas(16) float e[4]={E.x,E.y,E.z,orig_eye[3]},q[4];
    if(!sc::cam_abs(f3,u3,q))return false;
    if(!cam_set_safe(st,cam,e,q))return false;
    if(!verify_due)return true;
    verify_due=false;
    const unsigned r=side_verify(E,F,g,eok?ge:g,q);
    if(r==3){abs_dead=true;side_off(m,6);}
    else if(r==1 || r==2)side_off(m,r==2?5u:7u);
    return true;
}
// The follow camera (no side camera: rotation writes off, no ground, a camera fault, no block in time, or the side camera failed):
// the original rotation kept (its view forward read from the block every frame, we write no rotation), the eye kHoldDist
// back along it from the pair's middle at chest height, never under its ground + kEyeClear. Riding, the pair is
// checked on the frame just drawn (whoever placed that eye): kFollowOff frames in a row with its middle outside kFollowEdge of the
// screen (or behind the eye) end the ride for this hold — the only false. Anything else (no camera, no forward yet, the eye not taken)
// leaves the camera as it is and the ride goes on.
static bool follow_camera(Obj m,bool riding) {
    Obj a=seat(m,0),b=seat(m,1);
    const float C[3]={pc_x,(dm::flt(a,0xC4)+dm::flt(b,0xC4))*0.5f+kChest,pc_z};
    float c[80];unsigned vt=0;
    if(dm::read_cam(c,vt)==0) {
        V3 F{c[63],c[67],c[71]};
        if(vunit(F)){fol_f[0]=F.x;fol_f[1]=F.y;fol_f[2]=F.z;fol_f_ok=true;}
        if(riding) {
            const dm::ZoomClip k=dm::zoom_clip(c,C[0],C[1],C[2]);
            const bool off=k.w<1.0f || std::fabs(k.x)>kFollowEdge*k.w || std::fabs(k.y)>kFollowEdge*k.w;
            fol_off=off?fol_off+1:0;
            if(fol_off>=kFollowOff)return false;
        }
    }
    if(cam_dead || fol_dead || !fol_f_ok)return true;
    Obj st=nullptr,cam=stage_camera(st);
    if(!cam)return true;
    alignas(16) float eye[4]={0.0f,0.0f,0.0f,orig_eye[3]};
    sc::follow_eye(C,fol_f,hold_D,eye);
    bool gok=false;const float ge=dm::ground_at(m,eye[0],eye[2],gok);
    if(gok && eye[1]<ge+kEyeClear){eye[1]=ge+kEyeClear;++eye_clamps;}
    if(!cam_eye_safe(st,cam,eye))return true;
    if(!fol_written) {   // the first write of the hold: did the camera take our eye? (not taken: no eye writes for the run)
        alignas(16) float back[4],bq[4];
        if(!cam_get_safe(cam,back,bq))return true;
        if(dm::zoom_dist(back,eye)>1.0f){fol_dead=true;log_event("duel_manual_side",kModeFollow|(5u<<4),hold_frames,1);return true;}
    }
    memcpy(fol_last,eye,sizeof fol_last);fol_written=true;++fol_frames;
    return true;
}
// The hold ends: the original's eye back where the follow camera's still stands (local299 pull_end); our side camera is left to the
// round's own camera (the pair is put home about its middle now, still in that view).
static void follow_end() {
    if(!fol_written || cam_dead || !orig_ok)return;
    Obj st=nullptr,cam=stage_camera(st);
    alignas(16) float pos[4],q[4];
    if(cam && cam_get_safe(cam,pos,q) && dm::zoom_dist(pos,fol_last)<1.0f)cam_eye_safe(st,cam,orig_eye);
}
// Ride bookkeeping: frames, length, each seat's height over its ground (37D930 never sets a height from the terrain).
static void ride_note(Obj m,float dt) {
    ++ride_frames;ride_len+=kRideSpeed*dt;
    for(unsigned s=0;s<2;++s) {
        Obj x=seat(m,s);
        bool ok=false;const float g=dm::ground_at(m,dm::flt(x,0xC0),dm::flt(x,0xC8),ok);
        if(!ok){++ground_misses;continue;}
        const float d=dm::flt(x,0xC4)-g;
        if(d<ride_dmin)ride_dmin=d;
        if(d>ride_dmax)ride_dmax=d;
    }
}
// One hold frame: decide the camera (up to kQuatTries frames), then ride the circle (the centre on the camera side, the original
// riding speed), the enemy easing to its lead, the camera following (ours from the side, else the original rotation). local300 (user
// 「원형으로 돌게하면서 실제로 움직이게 바꿔준다며」): the ride no longer depends on our side camera; only a follow camera that lost the
// pair stops it (the pair home, gallop in place).
static void hold_ride(Obj m) {
    const float dt=frame_dt();
    if(side_wait) {
        if(try_side(m))side_wait=false;
        else if(++side_tries>=kQuatTries) {
            side_wait=false;ride_begin(false);dist_set(3,0);side_mode=kModeFollow;
            log_event("duel_manual_side",kModeFollow|(1u<<4),hold_frames,side_tries);
        }
        if(side_wait)return;
    }
    if(side_mode==kModeStill){follow_camera(m,false);return;}
    // local307: a gap rides straight on along the original heading (the 합 after it starts where the gap ends: nothing to put back), a
    // full hold circles towards the camera side (the pair as one: both on the same angular speed); a gap turned full circles from here
    if(hold_kind!=sc::HoldGap) {
        ride_t+=dt;
        ph=wrap_pi(ph-cam_side*(kRideSpeed/kCircleR)*dt);
    }
    float fx,fz;dir_of(ph,fx,fz);
    pc_x+=fx*kRideSpeed*dt;pc_z+=fz*kRideSpeed*dt;
    const float s=ride_t>=kLeadEase?1.0f:ride_t/kLeadEase,e=s*s*(3.0f-2.0f*s);
    for(unsigned k=0;k<2;++k){off_f[k]=off0_f[k];off_l[k]=off0_l[k];off_dh[k]=off0_dh[k]*(1.0f-e);}
    place_pair(m,pc_x,pc_z,ph);
    ride_note(m,dt);
    if(side_mode==kModeSide) {
        Obj st=nullptr,cam=stage_camera(st);
        if(!cam || cam_dead || !side_camera(m,st,cam)) {if(side_mode==kModeSide)side_off(m,cam_dead?4u:5u);}
    }
    if(side_mode==kModeFollow && !follow_camera(m,true)) {   // the pair left the view: back to the hold-start place, gallop in place
        side_mode=kModeStill;fol_stopped=true;
        pc_x=hs_cx;pc_z=hs_cz;pair_home(m);++snaps;
        log_event("duel_manual_side",kModeStill|(8u<<4),hold_frames,fol_frames);
        follow_camera(m,false);
    }
}
// The pair back on its hold-start heading and offsets about its middle (the release cut, a skip, a bail); the round's own camera
// takes over from there. duel_manual_turnback: army why (1 release, 2 skip, 3 bail, 4 end) | side mode << 4 | turned around << 8,
// value turn in degrees + 1000, hex frames held | eye clamps << 16 | ground misses << 24. duel_manual_ride (local300): army side mode
// | why << 4 | follow stopped << 8 | ground misses << 16, value lowest seat height over its ground + 32768 | highest + 32768 << 16
// (both 32768 when no ground was read), hex frames ridden | length ridden / 10 << 16.
// local307 (user 「A 뒤에서 출발」): a gap released as a gap (never circled) arrives at the original seats; the few units a frame or a
// hitch leaves are closed at the release cut so the 합 plays on the original spot. duel_manual_arrive (up to kSeatLogs a scene): army
// why | closed << 4 | side mode << 8, value the middle's distance from the original one, hex frames held | gap ms filmed / 10 (time
// left at the camera decision) << 16 | gap length / 10 << 24 (local308: the installer's gap).
static void hold_finish(Obj m,unsigned why) {
    if(!scene || m!=scene)return;
    const float turn=wrap_pi(ph-hs_h);
    if(hold_kind==sc::HoldGap && ride_t==0.0f && side_mode) {
        const float dx=pc_x-hs_cx,dz=pc_z-hs_cz,miss=std::sqrt(dx*dx+dz*dz);
        const bool close=why==1 && miss<=kArriveSnap;
        if(close){pc_x=hs_cx;pc_z=hs_cz;}
        if(arrive_logs<kSeatLogs) {
            ++arrive_logs;
            log_event("duel_manual_arrive",why|(close?1u<<4:0u)|((side_mode&0xF)<<8),enc_u16(miss),
                      (hold_frames&0xFFFF)|(((gap_left_ms/10)&0xFF)<<16)|(((gap_len()/10)&0xFF)<<24));
        }
    }
    if(side_mode){pair_home(m,mod_features.duel_relay_cam && sc::kCcRoundCircle);++snaps;}
    follow_end();
    log_event("duel_manual_turnback",why|(side_mode<<4)|(flipped?1u<<8:0u),static_cast<unsigned>(static_cast<int>(turn*180.0f/kPi)+1000),
              (hold_frames&0xFFFF)|((eye_clamps&0xFF)<<16)|((ground_misses&0xFF)<<24));
    const bool seen=ride_dmin<=ride_dmax;
    log_event("duel_manual_ride",side_mode|(why<<4)|(fol_stopped?1u<<8:0u)|((ground_misses&0xFF)<<16),
              enc_i16(seen?ride_dmin:0.0f)|(enc_i16(seen?ride_dmax:0.0f)<<16),(ride_frames&0xFFFF)|((static_cast<unsigned>(ride_len*0.1f)&0xFFFF)<<16));
}
// ---- local447 combat camera and hit feel ([extensions] duel_relay_cam, user 2026-12-08 「1단계 바로 구현」, MANUAL_DUEL 10-20) ----
// local452 (MANUAL_DUEL 10-21): one shot sc::kCcCam (sc::kCcTwoShots: the round / hold pair with a hard cut, off), the side the
// player's duelist's at every cut, a hold whose player sits on the left of the travel turned around; the text below is local447's.
// One side tracking shot of the relay scene from its first hold to the duel end: every tick of states 9..0x10 (hold, rounds 9 / 0xA /
// 0xB / 0xD / 0xE) the stage camera is written last (duel_multi tick, after 37D600's clip, the hold camera and the riders), so the
// original round clips, the hold's distance jumps (kGapDist / kHoldDist) and duel_multi's round pull-back (skipped while we own the
// camera) no longer cut the view. The eye sits kCamAzim off the pair's travel axis on the player's side (fixed for the scene;
// duel_manual_script cc_axis keeps a reversed heading on the same side), kCamPitch down, sc::cc_distance by headcount; target = the
// pair's middle at chest height; both follow sc::cc_damp (kCcSmooth); the eye never under its ground + kEyeClear (that floor is damped
// too). A middle jumping more than sc::kCcSnap in one frame (state 9's re-seat, a hold start) is a match cut (no glide over the jump).
// The rotation is the absolute one (sc::cam_abs); the scene's first write is read back in the same tick (eye within kEyeApplied,
// forward / up within kQuatFwd / kQuatUp): no block for kQuatTries ticks or a wrong read-back ends this camera for the run (cc_dead,
// a wrong rotation also sets abs_dead), and the earlier cameras run again from the next tick. A rider box (seats, extras on stage) off
// the screen marks the scene; the next round boundary (state 9 begins, or a hold begins) widens once (sc::cc_widen), never mid-round.
// Hit feel: the hit is the original's once-flag of the HP step (decompile 1a4a447d: 377350 state 0xB +0x4BC, 377E60 state 0xD +0x4B8 /
// +0x4BC / +0x4C0, 377930 state 0xE +0x4B8; each also writes the seat HP +0x15C / +0x31C). On the tick it rises: hit-stop (the scene
// timer +0x4B0 and both seats' place / heading put back after each tick for sc::cc_hit stop_ms; a state or round change ends it at
// once; rider actions are never changed: local310 / v16.7 lessons; the model animation is not ours and may play on), a shake on the
// eye, and for a big hit (state 0xD / 0xE, a special in the 합, the last 합) the punch zoom. Results are untouched.
static const unsigned kCcLogs=80,kCcOutEvery=4;
static bool cc_on,cc_dead,cc_verified,cc_out,cc_have,cc_hold_prev,cc_punch,cc_pre_ok;
static unsigned cc_serial=~0u,cc_vtries,cc_last_state,cc_frames,cc_snaps,cc_widens,cc_hits,cc_bigs,cc_stops,cc_outs,cc_logs,cc_fighters;
static float cc_D,cc_side,cc_ux,cc_uz,cc_vux,cc_vuz,cc_floor,cc_vfloor,cc_dt=1.0f/60.0f;
static V3 cc_T,cc_E,cc_vT,cc_vE,cc_mid;
static LARGE_INTEGER cc_qpc;
static float cc_hit_t=-1.0f,cc_shake_amp,cc_shake_s;   // seconds since the last hit (-1 none)
static unsigned cc_pre_state,cc_pre_round,cc_pre_f[4];
// local452: the shot in use (0 none yet, 1 one shot or the round shot, 2 the hold shot of sc::kCcTwoShots; a change is a cut), the
// framing shot's distance (widened once a boundary when a rider left it), the cuts logged, the
// 일격 scene (a player duel whose original block rolled 일격: duel_manual_begin why 0x12, the original states play; the camera and its
// shake / punch only, from state 8 to the end, nothing of the scene is written), per-scene screen direction / nearest seat counts.
// local457: the pair's real motion (smoothed steps of the middle; the travel axis while it moves), the geometry log count, the
// flow (state 9's re-seat moved back onto the ride: the pair's middle last tick, moves made)
static float cc_mv_x,cc_mv_z;static V3 cc_mlast;static bool cc_mlast_ok,cc_flow_ok;static V3 cc_flow_mid;
static unsigned cc_geo_logs,cc_flow_moves,cc_flow_logs;
static unsigned cc_mode,cc_cut_logs,cc_form;static float cc_hold_D,cc_wide=1.0f,cc_fov_k=1.0f,cc_shake_now;
static float cc_fovy=-1.0f;static void rec_reset();   // local466 duel_rec
static unsigned cc_circle_logs,cc_circle_ticks,cc_mirrors;static sc::FlowState cc_fs;   // local467 round flow (sc::flow_step)
static Obj oh_scene;static unsigned oh_serial=~0u,oh_player;
static unsigned cc_dir_r,cc_dir_l,cc_inner,cc_outer,cc_flips;
static bool cc_swap_shot;   // local622: the 교대 list shot is on (duel_cam_swap logs the change)
static float cc_freeze_ms,cc_freeze_timer,cc_freeze_pos[2][4],cc_freeze_drift;
static unsigned cc_freeze_state,cc_freeze_round,cc_freeze_frames;
static void cc_reset() {
    cc_on=cc_verified=cc_out=cc_have=cc_hold_prev=cc_punch=cc_pre_ok=false;
    cc_vtries=cc_last_state=cc_frames=cc_snaps=cc_widens=cc_hits=cc_bigs=cc_stops=cc_outs=cc_logs=cc_fighters=0;
    cc_hit_t=-1.0f;cc_freeze_ms=0.0f;cc_freeze_drift=0.0f;cc_freeze_frames=0;
    cc_dir_r=cc_dir_l=cc_inner=cc_outer=cc_flips=0;cc_mode=cc_cut_logs=0;cc_swap_shot=false;
    cc_mv_x=cc_mv_z=0.0f;cc_mlast_ok=cc_flow_ok=false;cc_fs=sc::FlowState{};cc_mirrors=0;rec_reset();cc_geo_logs=cc_flow_moves=cc_flow_logs=cc_circle_logs=cc_circle_ticks=0;cc_form=~0u;cc_wide=1.0f;cc_fov_k=1.0f;cc_shake_now=sc::kCcCam.shake;
}
static bool cc_oh(Obj m) {return mod_features.duel_relay_cam && m && m==oh_scene && oh_serial==dm::scene_serial;}
static bool cc_live(Obj m) {
    return (mod_features.duel_relay_cam && scene && m==scene && on && !bailed && !auto_original && engine_on) || cc_oh(m);
}
static unsigned cc_player(Obj m) {return cc_oh(m)?oh_player:player_side;}
static bool cc_owns(Obj m) {return cc_on && !cc_dead && cc_live(m);}
// duel_cam_scene (scene end or stop): army why (1 duel end, 2 the scene left: bail / original / new scene, 3 camera dead) | frames
// written << 8 (cap 0xFFFF), value snaps | widens << 8 | off-screen marks << 16, hex hits | big hits << 8 | hit-stop ticks << 16.
static void cc_stop(unsigned why) {
    if(!cc_on)return;
    cc_on=false;
    log_event("duel_cam_scene",why|((cc_frames<65535u?cc_frames:65535u)<<8),(cc_snaps&0xFF)|((cc_widens&0xFF)<<8)|((cc_outs&0xFFFF)<<16),
              (cc_hits&0xFF)|((cc_bigs&0xFF)<<8)|((cc_stops&0xFFFF)<<16));
    // duel_cam_dir (local452): army sampled frames with the riders running screen-right | screen-left << 16, value frames with the
    // player's duelist nearer the eye | farther << 16, hex side + 2 (1 right of the travel, 3 left) | side changes << 8 | 일격 scene << 16.
    log_event("duel_cam_dir",(cc_dir_r&0xFFFF)|((cc_dir_l&0xFFFF)<<16),(cc_inner&0xFFFF)|((cc_outer&0xFFFF)<<16),
              static_cast<unsigned>(static_cast<int>(cc_side)+2)|((cc_flips&0xFF)<<8)|(oh_serial==dm::scene_serial?1u<<16:0u));
}
// The pair now: middle (x, z, the seats' mean height), the travel axis when both ride one way (false: keep the axis in use).
static bool cc_pair(Obj m,V3 &mid,float &fx,float &fz) {
    Obj sa=seat(m,0),sb=seat(m,1);
    mid=V3{(dm::flt(sa,0xC0)+dm::flt(sb,0xC0))*0.5f,(dm::flt(sa,0xC4)+dm::flt(sb,0xC4))*0.5f,(dm::flt(sa,0xC8)+dm::flt(sb,0xC8))*0.5f};
    const float ha=dm::flt(sa,0xF0),hb=dm::flt(sb,0xF0),sx=std::sin(ha)+std::sin(hb),sz=std::cos(ha)+std::cos(hb),n=std::sqrt(sx*sx+sz*sz);
    if(!(n>1.0f))return false;   // riding apart (a clash): the axis stays
    fx=sx/n;fz=sz/n;return true;
}
// duel_cam_start: army fighters | side + 1 << 8 | axis from the seats << 10, value distance.
static void cc_start(Obj m) {
    const bool oh=cc_oh(m);
    cc_reset();cc_on=true;
    if(oh)cc_fighters=2;
    else for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i)if(member[s][i])++cc_fighters;
    cc_D=cc_hold_D=sc::cc_view(true).dist;
    {   // local452: the game's vertical FOV against the preview's (sc::cc_fov_scale). duel_cam_fovk: army game fovy in 0.01 degrees, value
        // the distance factor * 1000, hex the preview's fovy in 0.01 degrees
        float c[80];unsigned vt=0;
        if(!dm::read_cam(c,vt) && c[49]>0.0f) {
            const float fovy=2.0f*std::atan(1.0f/c[49])*180.0f/kPi;
            cc_fovy=fovy;
            cc_fov_k=sc::cc_fov_scale(fovy);
            log_event("duel_cam_fovk",static_cast<unsigned>(fovy*100.0f),static_cast<unsigned>(cc_fov_k*1000.0f),static_cast<unsigned>(sc::kCcPreviewFovY*100.0f));
        }
    }
    V3 mid;float fx=0.0f,fz=1.0f;
    const bool axis=cc_pair(m,mid,fx,fz);
    if(!axis) {
        if(oh){const float h=dm::flt(seat(m,oh_player),0xF0);fx=std::sin(h);fz=std::cos(h);}   // the player's duelist's heading
        else dir_of(hs_h,fx,fz);
    }
    cc_ux=fx;cc_uz=fz;cc_vux=cc_vuz=0.0f;
    // local452: the side is taken at every cut from the player's seat (sc::cc_side_toward; frame), sc::kCcSide until then
    cc_side=sc::kCcSide;
    log_event("duel_cam_start",(cc_fighters&0xFF)|(static_cast<unsigned>(cc_side+1.0f)<<8)|(axis?1u<<10:0u)|(oh?1u<<11:0u),
              enc_u16(cc_D),0);
}
static float cc_tick_dt() {
    LARGE_INTEGER now;QueryPerformanceCounter(&now);
    if(!qpc_freq.QuadPart)QueryPerformanceFrequency(&qpc_freq);
    float dt=1.0f/60.0f;
    if(cc_qpc.QuadPart && qpc_freq.QuadPart)dt=static_cast<float>(static_cast<double>(now.QuadPart-cc_qpc.QuadPart)/static_cast<double>(qpc_freq.QuadPart));
    cc_qpc=now;
    if(dt<0.0f || dt>0.25f)dt=1.0f/60.0f;
    else if(dt>0.05f)dt=0.05f;
    return dt;
}
// The first write read back (the apply rewrites the block in the same tick, MOD_DEV_LESSONS L local290). duel_cam_verify: army result
// (0 good, 1 no block yet, 2 the eye is not ours, 3 forward / up off) | tries << 8, value forward dot * 1000 + 1000 | up dot << 16, hex eye gap.
static unsigned cc_verify(V3 E,V3 F,V3 U) {
    float c[80];unsigned vt=0;
    if(dm::read_cam(c,vt)){if(++cc_vtries>=kQuatTries)log_event("duel_cam_verify",1|(cc_vtries<<8),0,vt&0xFFFF);return 1;}
    // duel_cam_fov (local452, once a scene with the first read-back): the projection's scales c[44] / c[49] give the horizontal /
    // vertical field of view: army 2 atan(1 / c[44]) in 0.01 degrees, value 2 atan(1 / c[49]) in 0.01 degrees, hex c[44] * 1000.
    if(c[44]>0.0f && c[49]>0.0f)
        log_event("duel_cam_fov",static_cast<unsigned>(2.0f*std::atan(1.0f/c[44])*18000.0f/kPi),static_cast<unsigned>(2.0f*std::atan(1.0f/c[49])*18000.0f/kPi),
                  static_cast<unsigned>(c[44]*1000.0f));
    const float e3[3]={E.x,E.y,E.z},gap=dm::zoom_dist(c,e3);
    V3 Fb{c[63],c[67],c[71]},Ub{c[61],c[65],c[69]},Ue=U;
    const bool axes=vunit(Fb) && vunit(Ub) && vunit(Ue);
    const float df=axes?vdot(Fb,F):-1.0f,du=axes?vdot(Ub,Ue):-1.0f;
    const unsigned r=gap>=kEyeApplied?2u:!(df>kQuatFwd && du>kQuatUp)?3u:0u;
    log_event("duel_cam_verify",r|(cc_vtries<<8),enc_dot(df)|(enc_dot(du)<<16),enc_u16(gap));
    return r;
}
// A rider box off the screen in the block just applied (every kCcOutEvery frames): seats and the extras on stage, feet and head.
static bool cc_offscreen(Obj m) {
    float c[80];unsigned vt=0;
    if(dm::read_cam(c,vt))return false;
    auto out=[&](Obj x) {
        for(float up:{0.0f,295.0f}) {
            const dm::ZoomClip k=dm::zoom_clip(c,dm::flt(x,0xC0),dm::flt(x,0xC4)+up,dm::flt(x,0xC8));
            if(k.w<1.0f || std::fabs(k.x)>0.95f*k.w || std::fabs(k.y)>0.95f*k.w)return true;
        }
        return false;
    };
    for(unsigned s=0;s<2;++s)if(out(seat(m,s)))return true;
    for(unsigned r=0;r<2;++r)for(unsigned s=0;s<2;++s)if(dm::rider_on_stage(r,s) && out(dm::slot_of(dm::bank(r),s)))return true;
    return false;
}
// local452: the riders' screen direction through the block just applied (the pair riding together only) and which seat is nearer the
// eye (counts only: the side is the player's, never flipped by what the screen shows).
static void cc_screen_check(Obj m,V3 mid,bool together) {
    float c[80];unsigned vt=0;
    if(dm::read_cam(c,vt))return;
    const unsigned me=cc_player(m);
    Obj ps=seat(m,me),es=seat(m,1-me);
    auto d2=[&](Obj x){const float dx=dm::flt(x,0xC0)-c[0],dz=dm::flt(x,0xC8)-c[2];return dx*dx+dz*dz;};
    if(d2(ps)<=d2(es))++cc_inner;else ++cc_outer;
    if(!together)return;
    const dm::ZoomClip a=dm::zoom_clip(c,mid.x,mid.y,mid.z),k=dm::zoom_clip(c,mid.x+cc_ux*100.0f,mid.y,mid.z+cc_uz*100.0f);
    if(a.w<1.0f || k.w<1.0f)return;
    const float sx=k.x/k.w-a.x/a.w;
    if(sx>0.0f)++cc_dir_r;else if(sx<0.0f)++cc_dir_l;
}
// ---- local466 duel_rec (diagnostic builds): the scene recorded at kRecHz for the preview player (user 「게임실행전에 게임하고 동일하게 ..
// 일기토 를 볼 수 있음녀 좋을텐데」). Places relative to the scene's first recorded middle (rec_o, ground height), whole units.
// tools/duel_rec_export.py turns the lines into JSON (docs/MANUAL_DUEL.md 10-21). Per record:
//   duel_rec_cam   army record | state << 16 | holding << 24 | 일격 << 25 | camera side right << 26, value eye x + 32768 | z << 16,
//                  hex eye y + 32768 | aim y << 16
//   duel_rec_aim   army record | fovy in 0.01 degrees << 16 (65535 unread), value aim x + 32768 | z << 16, hex engine round | player
//                  side << 8 | ms since the scene start / 10 << 12
//   duel_rec_seat  army record | kind (0 duelist, 1 extra) << 16 | side << 17 | rank << 18 | player's << 19, value x + 32768 | z << 16,
//                  hex y + 32768 | facing (0..65535 = 0..2 pi) << 16
// Started by duel_rec_start: army scene serial, value rec_o x as an int + 2^31, hex rec_o z + 2^31 (rec_o y in duel_rec_start2 value).
#ifndef NO_RUNTIME_LOG
static const float kRecHz=10.0f;static const unsigned kRecMax=3000;   // 5 minutes at 10 / s
static float rec_acc;static unsigned rec_n,rec_serial;static bool rec_on;static V3 rec_o;static ULONGLONG rec_t0;
static unsigned rec_ang(float h) {float a=std::fmod(h,2.0f*kPi);if(a<0.0f)a+=2.0f*kPi;return static_cast<unsigned>(a/(2.0f*kPi)*65535.0f)&0xFFFF;}
static void rec_reset() {rec_on=false;rec_acc=0.0f;rec_n=0;}
static void rec_frame(Obj m,unsigned state,V3 E,V3 T) {
    if(rec_n>=kRecMax)return;
    rec_acc+=cc_dt;
    if(rec_on && rec_acc<1.0f/kRecHz)return;
    rec_acc=0.0f;
    Obj a=seat(m,0),b=seat(m,1);
    if(!rec_on) {
        rec_on=true;++rec_serial;rec_t0=GetTickCount64();
        rec_o=V3{(dm::flt(a,0xC0)+dm::flt(b,0xC0))*0.5f,(dm::flt(a,0xC4)+dm::flt(b,0xC4))*0.5f,(dm::flt(a,0xC8)+dm::flt(b,0xC8))*0.5f};
        log_event("duel_rec_start",rec_serial,static_cast<unsigned>(static_cast<long long>(rec_o.x)+2147483648LL),static_cast<unsigned>(static_cast<long long>(rec_o.z)+2147483648LL));
        log_event("duel_rec_start2",rec_serial,static_cast<unsigned>(static_cast<long long>(rec_o.y)+2147483648LL),static_cast<unsigned>(kRecHz));
    }
    const unsigned n=rec_n++&0xFFFF;
    const auto xz=[&](float x,float z){return enc_i16(x-rec_o.x)|(enc_i16(z-rec_o.z)<<16);};
    log_event("duel_rec_cam",n|((state&0xFF)<<16)|(holding?1u<<24:0u)|(cc_oh(m)?1u<<25:0u)|(cc_side>0.0f?1u<<26:0u),xz(E.x,E.z),enc_i16(E.y-rec_o.y)|(enc_i16(T.y-rec_o.y)<<16));
    const unsigned ms10=static_cast<unsigned>((GetTickCount64()-rec_t0)/10)&0xFFFFF;
    log_event("duel_rec_aim",n|((cc_fovy>0.0f?static_cast<unsigned>(cc_fovy*100.0f)&65535u:65535u)<<16),xz(T.x,T.z),
              (static_cast<unsigned>(duel.round)&0xFF)|((player_side&0xF)<<8)|(ms10<<12));
    for(unsigned s2=0;s2<2;++s2) {
        Obj x=seat(m,s2);
        log_event("duel_rec_seat",n|((s2&1u)<<17)|(s2==player_side?1u<<19:0u),xz(dm::flt(x,0xC0),dm::flt(x,0xC8)),enc_i16(dm::flt(x,0xC4)-rec_o.y)|(rec_ang(dm::flt(x,0xF0))<<16));
    }
    for(unsigned r=0;r<2;++r)for(unsigned s2=0;s2<2;++s2) {
        float p4[4];
        if(!dm::rider_pose(r,s2,p4))continue;
        log_event("duel_rec_seat",n|(1u<<16)|((s2&1u)<<17)|(r<<18)|(s2==player_side?1u<<19:0u),xz(p4[0],p4[2]),enc_i16(p4[1]-rec_o.y)|(rec_ang(p4[3])<<16));
    }
}
#else
static void rec_reset() {}
static void rec_frame(Obj,unsigned,V3,V3) {}
#endif
static void cc_frame_raw(Obj m) {
    if(cc_serial!=dm::scene_serial){cc_stop(2);cc_reset();cc_serial=dm::scene_serial;}
    const bool live=cc_live(m);
    const unsigned state=dword(m,0x4A0);
    const bool oh=cc_oh(m);
    if(!cc_on) {
        if(!live || cc_dead || abs_dead || !(oh?state==8:holding) || state>=0x11)return;   // relay: the first hold; 일격: its strike (state 8)
        cc_start(m);
    }
    if(!live || cc_dead){cc_stop(cc_dead?3u:2u);return;}
    if(state>=0x11){cc_stop(1);return;}
    const float dt=cc_dt;
    if(cc_hit_t>=0.0f)cc_hit_t+=dt;
    // a round boundary: the hold shot's one widening (never mid-round)
    const bool boundary=(state==9 && cc_last_state!=9) || (holding && !cc_hold_prev);
    cc_last_state=state;cc_hold_prev=holding;
    // a rider off the screen: one widening (sc::kCcWiden) at the next boundary, once a scene; local457: off (the user framed every
    // formation and asked for closer; local456 widened 1415 -> 1769 in both scenes of its run)
    if(sc::kCcWidenOn && boundary && cc_out && cc_wide<sc::kCcWiden) {
        cc_out=false;cc_wide=sc::kCcWiden;++cc_widens;
        log_event("duel_cam_widen",cc_widens,enc_u16(cc_hold_D*cc_wide),state);
    }
    if(state<(oh?8u:9u))return;
    // local452: the shot (user 「이런식의 느낌」, San11 duel): the hold shot while a hold runs (gap, 교대, 난입, the full hold), the round shot
    // otherwise and in the 일격 scene; a change is a hard cut
    const unsigned mode=sc::kCcTwoShots && !oh && holding?2u:1u;
    // local452 (user values 「이렇게 한번 해보자」): the camera of the formation on stage (sc::form_cam; the 일격 scene is 1:1), its distance
    // scaled to the game's FOV (cc_fov_k). duel_cam_form (on a change, up to the cut logs): army player count | enemy count << 4 |
    // state << 8, value distance, hex azimuth.
    unsigned np=1,ne=1;
    if(!oh) {
        const unsigned ps=player_side;
        for(unsigned r=0;r<2;++r){if(dm::rider_on_stage(r,ps))++np;if(dm::rider_on_stage(r,ps^1u))++ne;}
    }
    const sc::CcView &view=sc::kCcTwoShots?sc::cc_view(mode==2u):sc::form_cam(np,ne);
    const bool framing=!sc::kCcTwoShots || mode==2u;   // the shot that keeps every rider in (widened)
    const bool mode_cut=cc_mode!=0u && mode!=cc_mode;
    const unsigned form=np|(ne<<4);
    if(form!=cc_form && cc_cut_logs<20){++cc_cut_logs;log_event("duel_cam_form",form|((state&0xFF)<<8),enc_u16(view.dist*cc_fov_k),enc_u16(view.azim_deg));}
    cc_form=form;cc_hold_D=view.dist*cc_fov_k;cc_shake_now=view.shake;
    cc_mode=mode;cc_D=framing?cc_hold_D*cc_wide:view.dist*cc_fov_k;
    Obj st=nullptr,cam=stage_camera(st);
    if(!cam || cam_dead)return;
    V3 mid;float fx=cc_ux,fz=cc_uz;
    bool together=cc_pair(m,mid,fx,fz);
    // local457: the travel is the pair's real motion while it moves (the seats' heading only when it stands); local456's round shots
    // were reported from behind with azimuth 140 (in front), so the heading may not be the motion there (duel_cam_geo measures it)
    const float hfx=fx,hfz=fz;
    {
        const float mdx=mid.x-cc_mlast.x,mdz=mid.z-cc_mlast.z;
        if(cc_mlast_ok && mdx*mdx+mdz*mdz<sc::kCcSnap*sc::kCcSnap){cc_mv_x=cc_mv_x*0.85f+mdx;cc_mv_z=cc_mv_z*0.85f+mdz;}
        else{cc_mv_x=cc_mv_z=0.0f;}
        cc_mlast=mid;cc_mlast_ok=true;
    }
    const float mv=std::sqrt(cc_mv_x*cc_mv_x+cc_mv_z*cc_mv_z);
    const bool moving=mv>sc::kCcMoveMin;
    if(moving){fx=cc_mv_x/mv;fz=cc_mv_z/mv;together=true;}
    // local452: a pair riding the other way is a cut onto the same screen direction (local447 kept the axis, so the riders then ran
    // the other way on the screen: 「언제는 왼쪽으로 가다가 언제는 오른쪽으로」)
    const bool reversed=together && sc::cc_reversed(fx,fz,cc_ux,cc_uz);
    bool gok=false;const float g=dm::ground_at(m,mid.x,mid.z,gok);
    V3 Td{mid.x,(gok && g>mid.y?g:mid.y)+view.aim,mid.z};
    const float jx=mid.x-cc_mid.x,jz=mid.z-cc_mid.z;
    const bool snap=!cc_have || reversed || mode_cut || jx*jx+jz*jz>sc::kCcSnap*sc::kCcSnap;
    cc_mid=mid;
    if(snap) {
        cc_ux=fx;cc_uz=fz;cc_vux=cc_vuz=0.0f;
        // local452 (user 「원래는 플레이어가 안쪽으로」): the camera on the player's duelist's side of the travel at every cut
        Obj ps=seat(m,cc_player(m));
        const float lat=(dm::flt(ps,0xC0)-mid.x)*-cc_uz+(dm::flt(ps,0xC8)-mid.z)*cc_ux;
        const float side=sc::cc_side_toward(lat,cc_side);
        if(side!=cc_side){cc_side=side;++cc_flips;}
        if(cc_cut_logs<20) {   // duel_cam_cut (up to 20 a scene): army shot | state << 8 | reversed << 16 | shot changed << 17, value side + 2, hex lateral + 32768
            ++cc_cut_logs;
            log_event("duel_cam_cut",mode|((state&0xFF)<<8)|(reversed?1u<<16:0u)|(mode_cut?1u<<17:0u),static_cast<unsigned>(static_cast<int>(cc_side)+2),enc_i16(lat));
        }
    }
    else {
        cc_ux=sc::cc_damp(cc_ux,fx,cc_vux,sc::kCcAxisSmooth,dt);cc_uz=sc::cc_damp(cc_uz,fz,cc_vuz,sc::kCcAxisSmooth,dt);
        const float n=std::sqrt(cc_ux*cc_ux+cc_uz*cc_uz);
        if(n>1e-3f){cc_ux/=n;cc_uz/=n;}else{cc_ux=fx;cc_uz=fz;}
    }
    {   // local622: the 교대 list is up -> farther, the aim back towards the player's waiting riders (the springs below glide it)
        const bool swap_shot=holding && list_open==2 && np>1u;
        if(swap_shot) {cc_D*=sc::kCcSwapWide;const float back=sc::cc_swap_back(np,ne);Td.x+=cc_ux*back;Td.z+=cc_uz*back;}
        if(swap_shot!=cc_swap_shot) {
            cc_swap_shot=swap_shot;
            if(cc_cut_logs<20){++cc_cut_logs;log_event("duel_cam_swap",(swap_shot?1u:0u)|(np<<4)|(ne<<8),enc_u16(cc_D),0);}
        }
    }
    Td.x+=cc_ux*view.ahead;Td.z+=cc_uz*view.ahead;   // local452: the aim along the travel (sc::CcView ahead)
    float o3[3];sc::cc_offset(cc_ux,cc_uz,cc_side,view.azim_deg*kPi/180.0f,view.pitch_deg*kPi/180.0f,o3);
    const V3 o{o3[0],o3[1],o3[2]};
    const V3 Ed=vadd(Td,vmul(o,cc_D));
    bool fok=false;const float gf=dm::ground_at(m,Ed.x,Ed.z,fok);
    const float floor_d=fok?gf+kEyeClear:-1e9f;
    // local465: the spring works on the aim and eye relative to the pair's middle (cc_T / cc_E are offsets from M), so the shot moves
    // with the riders and only turns and height changes glide. local447-457 sprang the world points: at the ride's 1200 / s the
    // critically damped 0.3 s spring trails by 1200 x 0.3 = 360, so in every ride (holds) the aim sat behind the pair and the eye
    // about 360 nearer: the pair low on the screen, the shot close (user 「대기화면」 vs the rounds, local457).
    // The offsets spring in the travel's frame (ahead, left, up): on the circle the frame turns with the axis and the spring adds no
    // turn lag of its own (world offsets lagged the circle's 0.86 rad / s by another 0.3 s, about 15 degrees of azimuth).
    const V3 M{mid.x,0.0f,mid.z};
    const auto to_frame=[&](V3 v){return V3{v.x*cc_ux+v.z*cc_uz,v.y,-v.x*cc_uz+v.z*cc_ux};};
    const auto from_frame=[&](V3 v){return V3{v.x*cc_ux-v.z*cc_uz,v.y,v.x*cc_uz+v.z*cc_ux};};
    const V3 Tdo=to_frame(vsub(Td,M)),Edo=to_frame(vsub(Ed,M));
    if(snap) {
        if(cc_have)++cc_snaps;
        cc_T=Tdo;cc_E=Edo;cc_vT=cc_vE=V3{0.0f,0.0f,0.0f};cc_floor=floor_d;cc_vfloor=0.0f;cc_have=true;
    } else {
        cc_T=V3{sc::cc_damp(cc_T.x,Tdo.x,cc_vT.x,sc::kCcSmooth,dt),sc::cc_damp(cc_T.y,Tdo.y,cc_vT.y,sc::kCcSmooth,dt),sc::cc_damp(cc_T.z,Tdo.z,cc_vT.z,sc::kCcSmooth,dt)};
        cc_E=V3{sc::cc_damp(cc_E.x,Edo.x,cc_vE.x,sc::kCcSmooth,dt),sc::cc_damp(cc_E.y,Edo.y,cc_vE.y,sc::kCcSmooth,dt),sc::cc_damp(cc_E.z,Edo.z,cc_vE.z,sc::kCcSmooth,dt)};
        if(fok)cc_floor=cc_floor<-1e8f?floor_d:sc::cc_damp(cc_floor,floor_d,cc_vfloor,sc::kCcSmooth,dt);
    }
    if(cc_E.y<cc_floor)cc_E.y=cc_floor;
    // hit feel on top of the smoothed shot (never fed back into the spring)
    V3 T=vadd(M,from_frame(cc_T)),E=vadd(M,from_frame(cc_E));
    if(cc_punch && cc_hit_t>=0.0f && view.punch>0.0f)E=vadd(T,vmul(vsub(E,T),sc::cc_punch(cc_hit_t,view.punch)));
    float sh[3];sc::cc_shake(cc_hit_t,cc_shake_s,cc_shake_amp,sh);
    const V3 shv{sh[0],sh[1],sh[2]};
    T=vadd(T,shv);E=vadd(E,shv);
    if(E.y<cc_floor)E.y=cc_floor;
    V3 F=vsub(T,E);
    if(!vunit(F))return;
    const V3 U=vsub(V3{0.0f,1.0f,0.0f},vmul(F,F.y));
    const float f3[3]={F.x,F.y,F.z},u3[3]={U.x,U.y,U.z};
    alignas(16) float cur[4],cq[4],q[4];
    if(!sc::cam_abs(f3,u3,q) || !cam_get_safe(cam,cur,cq))return;
    alignas(16) float e4[4]={E.x,E.y,E.z,cur[3]};
    if(!cam_set_safe(st,cam,e4,q))return;
    ++cc_frames;
    rec_frame(m,state,E,T);
    // duel_cam_geo (local457, at the first frame, every 120 frames and at a reversal, up to 40 a scene): army state | shot << 8 |
    // holding << 12 | moving << 13, value the eye's ground distance from the aim | eye height over the aim << 16, hex dot(eye direction,
    // travel in use) | dot(seats' heading, motion) << 16 (both * 1000 + 1000; the second 1000 when standing)
    if((cc_frames==1 || cc_frames%120==0 || reversed) && cc_geo_logs<40) {
        ++cc_geo_logs;
        const float ex=E.x-T.x,ez=E.z-T.z,eh=std::sqrt(ex*ex+ez*ez);
        const float de=eh>1.0f?(ex*cc_ux+ez*cc_uz)/eh:0.0f,dh=moving?(hfx*cc_mv_x+hfz*cc_mv_z)/mv:0.0f;
        log_event("duel_cam_geo",(state&0xFF)|(mode<<8)|(holding?1u<<12:0u)|(moving?1u<<13:0u),enc_u16(eh)|(enc_u16(E.y-T.y)<<16),enc_dot(de)|(enc_dot(dh)<<16));
    }
    if(!cc_verified) {
        const unsigned r=cc_verify(E,F,U);
        if(r==0)cc_verified=true;
        else if(r==3){abs_dead=true;cc_dead=true;}
        else if(r==2 || cc_vtries>=kQuatTries)cc_dead=true;
        if(cc_dead){log_event("duel_cam_dead",r,cc_frames,0);cc_stop(3);}
        return;
    }
    if(cc_frames%kCcOutEvery==0)cc_screen_check(m,mid,together);
    if(framing && !cc_out && cc_frames%kCcOutEvery==0 && cc_offscreen(m)){cc_out=true;++cc_outs;}   // the framing shot keeps every rider in
}
// Before the scene tick: the state, round and the hit once-flags (+0x4B8 / +0x4BC / +0x4C0) the tick may raise; the frame time.
static void cc_before_raw(Obj m) {
    cc_dt=cc_tick_dt();   // once a tick: the hit-stop and the camera share it
    cc_pre_ok=cc_live(m);
    if(!cc_pre_ok)return;
    cc_pre_state=dword(m,0x4A0);cc_pre_round=dword(m,0x4A8);
    for(unsigned i=0;i<4;++i)cc_pre_f[i]=dword(m,0x4B8+4*i);   // +0x4C4: state 8's (일격) HP step (379790)
}
static void cc_freeze_end(unsigned why) {   // duel_cam_freeze: army why (1 time up, 2 state or round changed) | ticks << 8, value drift put back (whole units)
    if(cc_freeze_ms<=0.0f && !cc_freeze_frames)return;
    log_event("duel_cam_freeze",why|((cc_freeze_frames&0xFFFF)<<8),enc_u16(cc_freeze_drift),0);
    cc_freeze_ms=0.0f;cc_freeze_frames=0;cc_freeze_drift=0.0f;
}
// After the scene tick (before the relay's own frame and the riders): a running hit-stop puts the timer and the seats back; else a
// once-flag that rose this tick is a hit. duel_cam_hit (up to kCcLogs a scene): army state | big << 8 | flags risen << 9 | camera ours
// << 12 | hit-stop << 13, value seat HP side 0 | side 1 << 16, hex engine round | timer * 100 << 8.
// local457 flow (user 「합싸우는것도 매번 같은장소를 걷게하니까 한합겨루고 버벅버벅거리고」): state 9 re-seats the pair at the same place after
// every 합 (the original round setup); outside a hold a jump of the pair's middle (sc::kCcSnap .. sc::kCcFlowMax) in states 9..0x10 is
// moved back: both seats (place, the 37D930 target +0xE0 / +0xE8, height from the ground) by the jump, so the ride and the 합 go on
// where the pair is. The round states re-centre +0x5D0 on the seats every frame. duel_cam_flow (up to 12 a scene): army state | moves
// << 8, value the jump's x + 32768 | z << 16.
// local465 circle (user 16:56 「합겨룰떄도 원을돌게 만들어야함. 안그러면 지형이 이상한곳으로 가버려」): outside a hold the rounds ride the
// hold's circle on: every tick both seats' heading (+0xF0, 37D930 moves 0x0C along it) turns by the pair's forward step / kCircleR
// towards the camera side (hold_ride's turn), cc_phi the turn so far against the original's frame. A heading the original rewrote
// (not the value written last tick) gets cc_phi on top. State 9's re-seat (a jump of the middle) is turned about the original middle by
// the player's heading change (last tick's - the re-seat's) and moved back onto the ride, so the 합 starts on the circle where the pair
// is. duel_cam_circle (up to 40 a scene): a re-seat (local466): army state | re-seats << 8 | heading reset << 24 | mirrored << 25 | cam_side +1 << 26 | known by the original spot << 27 (local467),
// value places' turn in degrees + 1000 | heading's turn + 1000 << 16, hex the player's lateral (hs_l sense, + 32768) before a mirror; every 120 round ticks: army state | 0xFF << 8, value cc_phi in degrees + 1000 | forward step + 32768 << 16, hex headings the
// original changed | of those taken as resets << 16.
static void cc_flow(Obj m,unsigned state) {
    if(!cc_on || cc_oh(m)){cc_fs.ok=cc_fs.hd_ok=false;cc_flow_ok=false;return;}
    const bool run=!holding && state>=9 && state<=0x10;
    sc::ReSeat rs[2];
    for(unsigned k=0;k<2;++k){Obj x=seat(m,k);rs[k]=sc::ReSeat{dm::flt(x,0xC0),dm::flt(x,0xC8),dm::flt(x,0xE0),dm::flt(x,0xE8),dm::flt(x,0xF0)};}
    const sc::FlowOut o=sc::flow_step(cc_fs,rs,player_side,run,cam_side,kCircleR,sc::kCcRoundCircle);
    cc_flow_mid=V3{cc_fs.mid_x,0.0f,cc_fs.mid_z};cc_flow_ok=true;
    if(!o.moved)return;
    for(unsigned k=0;k<2;++k) {
        Obj x=seat(m,k);
        dm::flt(x,0xC0)=rs[k].x;dm::flt(x,0xC8)=rs[k].z;dm::flt(x,0xE0)=rs[k].tx;dm::flt(x,0xE8)=rs[k].tz;dm::flt(x,0xF0)=rs[k].h;
        bool ok=false;const float fl_y=dm::ground_at(m,rs[k].x,rs[k].z,ok);
        if(ok)dm::flt(x,0xC4)=fl_y;
    }
    if(o.reseat) {
        cc_flow_moves=cc_fs.moves;cc_mirrors=cc_fs.mirrors;
        if(cc_flow_logs<12){++cc_flow_logs;log_event("duel_cam_flow",(state&0xFF)|((cc_flow_moves&0xFFFF)<<8),enc_i16(o.dx)|(enc_i16(o.dz)<<16),0);}
        if(cc_circle_logs<40){++cc_circle_logs;log_event("duel_cam_circle",(state&0xFF)|((cc_flow_moves&0xFFFF)<<8)|(o.hd_reset?1u<<24:0u)|(o.mirrored?1u<<25:0u)|(cam_side>0.0f?1u<<26:0u)|(o.by_spot?1u<<27:0u),
            static_cast<unsigned>(static_cast<int>(o.turn*180.0f/kPi)+1000)|(static_cast<unsigned>(static_cast<int>(o.hturn*180.0f/kPi)+1000)<<16),enc_i16(o.hl));}
    } else if(++cc_circle_ticks%120u==0u && cc_circle_logs<40u) {
        ++cc_circle_logs;log_event("duel_cam_circle",(state&0xFF)|(0xFFu<<8),
            static_cast<unsigned>(static_cast<int>(cc_fs.phi*180.0f/kPi)+1000)|(enc_i16(o.step)<<16),(cc_fs.rewrites&0xFFFF)|((cc_fs.resets&0xFFFF)<<16));
    }
}
static void cc_after_raw(Obj m) {
    if(!cc_pre_ok)return;
    const unsigned state=dword(m,0x4A0),rnd=dword(m,0x4A8);
    const bool same=state==cc_pre_state && rnd==cc_pre_round;
    if(cc_freeze_ms>0.0f) {
        if(!same || state!=cc_freeze_state || rnd!=cc_freeze_round){cc_freeze_end(2);return;}
        for(unsigned s=0;s<2;++s) {
            Obj x=seat(m,s);
            const float dx=dm::flt(x,0xC0)-cc_freeze_pos[s][0],dz=dm::flt(x,0xC8)-cc_freeze_pos[s][2];
            cc_freeze_drift+=std::sqrt(dx*dx+dz*dz);
            dm::flt(x,0xC0)=cc_freeze_pos[s][0];dm::flt(x,0xC4)=cc_freeze_pos[s][1];dm::flt(x,0xC8)=cc_freeze_pos[s][2];dm::flt(x,0xF0)=cc_freeze_pos[s][3];
        }
        dm::flt(m,0x4B0)=cc_freeze_timer;
        ++cc_stops;++cc_freeze_frames;
        cc_freeze_ms-=cc_dt*1000.0f;
        if(cc_freeze_ms<=0.0f)cc_freeze_end(1);
        return;
    }
    cc_flow(m,state);   // local457
    if(!same)return;
    unsigned rose=0;
    for(unsigned i=0;i<4;++i)if(!cc_pre_f[i] && dword(m,0x4B8+4*i))rose|=1u<<i;
    const bool oh=cc_oh(m);
    rose&=oh?(state==8?8u:0u):state==0xB?2u:state==0xD?7u:state==0xE?1u:0u;
    if(!rose)return;
    bool big=true;   // 일격: the strike
    if(!oh) {
        const s11::RoundResult &rr=rounds[0].r;
        const bool special=block_n>=1 && ((rr.side[0].special>=0 && rr.side[0].special<8) || (rr.side[1].special>=0 && rr.side[1].special<8));
        big=state==0xD || state==0xE || special || final_ready;
    }
    const sc::CcHit h=sc::cc_hit(big,cc_shake_now);   // the shot in use (local452)
    ++cc_hits;if(big)++cc_bigs;
    const bool cam=cc_owns(m);
    if(cam){cc_hit_t=0.0f;cc_shake_amp=h.shake_amp;cc_shake_s=h.shake_s;cc_punch=h.punch;}
    const bool stop=!holding && !oh;   // the 일격 scene is never held (its states and seats stay the original's)
    if(stop) {
        cc_freeze_ms=h.stop_ms;cc_freeze_timer=dm::flt(m,0x4B0);cc_freeze_state=state;cc_freeze_round=rnd;cc_freeze_frames=0;cc_freeze_drift=0.0f;
        for(unsigned s=0;s<2;++s){Obj x=seat(m,s);cc_freeze_pos[s][0]=dm::flt(x,0xC0);cc_freeze_pos[s][1]=dm::flt(x,0xC4);cc_freeze_pos[s][2]=dm::flt(x,0xC8);cc_freeze_pos[s][3]=dm::flt(x,0xF0);}
    }
    if(cc_logs<kCcLogs) {
        ++cc_logs;
        const float t100=dm::flt(m,0x4B0)*100.0f;
        log_event("duel_cam_hit",(state&0xFF)|(big?1u<<8:0u)|(rose<<9)|(cam?1u<<12:0u)|(stop?1u<<13:0u),seat_hp(m),
                  (static_cast<unsigned>(duel.round)&0xFF)|((t100>0.0f && t100<16777215.0f?static_cast<unsigned>(t100):0u)<<8));
    }
}
// duel_cam_exception: army 1 camera / 2 before / 3 after (the feature stops for the run)
static void cc_fault(unsigned where) {cc_dead=true;cc_on=false;cc_freeze_ms=0.0f;cc_pre_ok=false;log_event("duel_cam_exception",where,0,0);}
static void cc_before(Obj m) {if(!mod_features.duel_relay_cam || !m || cc_dead)return;__try {cc_before_raw(m);}__except(EXCEPTION_EXECUTE_HANDLER) {cc_fault(2);}}
static void cc_after(Obj m) {if(!mod_features.duel_relay_cam || !m || cc_dead)return;__try {cc_after_raw(m);}__except(EXCEPTION_EXECUTE_HANDLER) {cc_fault(3);}}
static void cc_frame(Obj m) {if(!mod_features.duel_relay_cam || !m || cc_dead)return;__try {cc_frame_raw(m);}__except(EXCEPTION_EXECUTE_HANDLER) {cc_fault(1);}}

// duel_multi's round crane: rounds keep the original rotation (local300: the user asked for the hold only; local299 never aimed either).
static bool look_at(const float *,const float *,float *) {return false;}
static bool aim_after(Obj,Obj,float *,float *) {return true;}

// The engine side the gauge shows on the left (bars_step's rule: the gauge's left seat is seat 1 -> side 1).
static unsigned gauge_left_side(Obj m) {
    Obj g=gauge_of(m);
    return g && pointer(g,0x180)==seat(m,1)?1u:0u;
}
// ---- stage ----
// The engine's fighters of round k of the block on stage (k 1..block_n): a member who came in leaves the ground, a new fighter takes
// the seat. A join or a special of round k shows its caption now. duel_manual_swap: army side
// | round << 4 | block << 8 | swap_in result << 12 | joined << 16, value incoming id | outgoing id << 16, hex incoming HP | slot in << 8
// | slot out << 12.
static void show_round(Obj m,int k) {
    const Round &R=rounds[k-1];
    for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i)disp_hp[s][i]=k==1?pre_hp[s][i]:rounds[k-2].hp[s][i];
    for(unsigned s=0;s<2;++s) {   // local299 (user 「필살기 써도 필살기 바가 안달고」): a special's cost leaves the bar as its round starts
        int v=k==1?blk_morale[s]:rounds[k-2].r.side[s].morale;   // (the round's other gains show with the next round)
        const int a=R.r.side[s].special;   // -1 none, else the San11 action
        if(a>=0 && a<8)v-=s11::kCost[a];
        disp_morale[s]=v<0?0:v;
    }
    bool any=false,cut_shown=false;
    wchar_t text[256]=L"",name[40];
    // local301 (user 「하얀색 텍스트로 난입 … 만화책 스럽게 난입 !~ 이런 큰글자로 한단어로 딱 스티커?처럼」): a join is the drawn sticker
    // 「난입!」 on the joiner's half of the screen (the HUD shows who came in); local303 (user 「아직도 하얀 글씨 뭐 뜨는데 아무것도
    // 안보여 난입처럼 스티커화」): a swap 「교대!」 and a special 「필살기! / 기합! / 견수! / 급소! / 무쌍!」 the same way; local306 「퇴각!」
    // and the criticals 「연속 공격! / 자동 견수! / 투지 상승!」. A side mostly has one event a round (a special round has no joins,
    // swaps or exchange, a join drops that round's swap; a joiner in 일격 중시 may roll a critical at once); a second one, or a kind Present has not
    // made yet on this device, or a scene whose overlay never drew (ov_dead), keeps its caption (「X 난입!」, 「교대! A → B」, 「X 필살기!」).
    // duel_manual_sticker: army left kind + 1 | right kind + 1 << 5 | left side << 10 | caption kept << 11 (5-bit kinds since rps; local303-545:
    // << 4 / << 8 / << 9), value round | block << 8.
    const bool overlay=!duel_digits::broken() && !ov_dead;
    int on_half[2]={-1,-1};   // the sticker kind on the left / right half
    int cell_kind[2][2]={{-1,-1},{-1,-1}},half_act[2]={-1,-1};
    bool cell_won[2][2]={},cell_lost[2][2]={},half_crit[2]={},half_special[2]={},cells_any=false;
    const unsigned left_side=gauge_left_side(m);
    for(unsigned s=0;s<2;++s) {
        const s11::SideResult &sr=R.r.side[s];
        const bool joined=sr.join_in>=0 && sr.join_in<kMembers;
        if(joined && !shown[s][sr.join_in]){shown[s][sr.join_in]=true;++joins;}
        // local305: a joiner the join hold seated already showed its sticker; a join hold whose 합 brought in someone else is logged
        // (duel_manual_join_miss: army side | joiner seated + 1 << 4 | joiner now + 1 << 8, value engine round)
        const bool peeked=joined && join_peeked[s]==sr.join_in;
        if(join_peeked[s]>=0 && !peeked) {
            ++join_misses;
            log_event("duel_manual_join_miss",s|(static_cast<unsigned>(join_peeked[s]+1)<<4)|(static_cast<unsigned>(sr.join_in+1)<<8),static_cast<unsigned>(duel.round),0);
        }
        const int a=sr.active;
        const unsigned half=s==left_side?0u:1u;
        auto take=[&](int kind){if(kind<0 || on_half[half]>=0 || !overlay || !duel_digits::sticker_ready(kind))return false;on_half[half]=kind;return true;};
        // local298 (user 「교대」 feedback): a join names the joiner (join_in), a swap reads 「교대! A → B」, a special its fighter.
        auto add=[&](const wchar_t *part){if(text[0])wcsncat_s(text,L"   ",_TRUNCATE);wcsncat_s(text,part,_TRUNCATE);};
        wchar_t part[96];
        if(joined && !peeked && !take(duel_digits::SJoin)) {name_of(member[s][sr.join_in],name,40);swprintf_s(part,L"%ls 난입!",name);add(part);}
        if(sr.swap_in>=0 && sr.swap_in<kMembers && sr.swap_out>=0 && sr.swap_out<kMembers && !take(duel_digits::SSwap)) {
            wchar_t from[40];
            name_of(member[s][sr.swap_out],from,40);name_of(member[s][sr.swap_in],name,40);
            swprintf_s(part,L"교대! %ls → %ls",from,name);add(part);
        }
        if(sr.special>=0 && sr.special<6 && kActionName[sr.special][0] && !take(kActionSticker[sr.special])) {
            name_of(a>=0 && a<kMembers?member[s][a]:nullptr,name,40);
            swprintf_s(part,L"%ls %ls!",name,kActionName[sr.special]);add(part);
        }
        // local306: the attacking side's critical (연속 공격 / 자동 견수 / 투지 상승) on its half
        if(sr.move>=5 && sr.move<=7 && !take(kMoveSticker[sr.move-5])) {
            name_of(a>=0 && a<kMembers?member[s][a]:nullptr,name,40);
            swprintf_s(part,L"%ls %ls!",name,kMoveName[sr.move-5]);add(part);
        }
        // local623 duel_manual_drain: army side | round << 4, value 투지 the other side's 급소 took, hex 투지 left
        if(sr.special_drain>0)log_event("duel_manual_drain",s|(static_cast<unsigned>(k)<<4),static_cast<unsigned>(sr.special_drain),static_cast<unsigned>(sr.morale));
        // rps 2026-12-11: the side's action of the 합 on its half (both sides every 합, so the pick reads at once), a critical hit as
        // 「크리티컬!」; an action without its sticker made yet shows nothing (a caption every 합 would cover the scene), a critical keeps
        // its caption
        if(sr.act>=0 && sr.act<sc::kActs) {
            if(sr.crit) {
                if(!take(duel_digits::SCritHit)) {name_of(a>=0 && a<kMembers?member[s][a]:nullptr,name,40);swprintf_s(part,L"%ls 크리티컬!",name);add(part);}
            }
            // 2026-12-17 (user 「새로만든 아이콘으로 보여줘서 상성에서 이기면 그 아이콘을 크게 강조」): the action's two cells on its half
            const s11::SideResult &foe=R.r.side[s^1u];
            for(int i=0;i<2;++i){cell_kind[half][i]=sr.cell[i];cell_won[half][i]=sr.cell_won[i];cell_lost[half][i]=foe.act>=0 && foe.cell_won[i];}
            half_act[half]=sr.act;half_crit[half]=sr.crit;
            cells_any=true;
        }
        else if(sr.special_foe_act>=0 && sr.special_foe_act<sc::kActs) {
            // local623 / 624 (user 「상대가 필살기 쓸때 내 행동에 수비표시가 안들어오는거같아」): the action this side had picked when the other
            // side's special ran: 수비 plain (it halves the damage), the others dark (the special broke them)
            for(int i=0;i<2;++i){cell_kind[half][i]=s11::kActCell[sr.special_foe_act][i];cell_lost[half][i]=!sr.special_guarded;}
            half_act[half]=sr.special_foe_act;cells_any=true;
        }
        else if(sr.special>=0 && sr.special<6 && sr.special!=3){half_special[half]=true;cells_any=true;}   // a special: the red burst in its slot
        // local303: a seated fighter the join cut hit (the other side's stronger joiner) drops as the round starts — the incoming
        // fighter's writes (the round's HP-before cell of the live block and blk, the seat's HP and its copy) — so the cut shows apart
        // from the round's damage. duel_manual_join_cut_show: army side | round << 4 | block << 8, value HP before | after << 8.
        if(sr.join_cut>0 && sr.join_in<0 && sr.swap_in<0 && a>=0 && a<kMembers && a==seated[s]) {
            const int before=clamp_hp(R.hp_in[s]),hp=clamp_hp(R.hp_in[s]-sr.join_cut);
            Obj x=seat(m,s);
            dm::put32(x,0x3C,static_cast<unsigned>(hp));
            const int at=sc::row_base(static_cast<int>(row_of_side[s]))+4+k-1;
            reinterpret_cast<int *>(m+0x60)[at]=hp;blk[at]=hp;dm::put32(x,0x48+static_cast<unsigned>(4+k-1)*4,static_cast<unsigned>(hp));
            disp_hp[s][a]=hp;cut_shown=true;
            log_event("duel_manual_join_cut_show",s|(static_cast<unsigned>(k)<<4)|((blocks&0xF)<<8),static_cast<unsigned>(before)|(static_cast<unsigned>(hp)<<8),0);
        }
        if(a<0 || a>=kMembers || a==seated[s] || !member[s][a])continue;
        shown[s][a]=true;
        Obj in=member[s][a],out=member[s][seated[s]];
        const unsigned r=dm::swap_in(m,s,in,blocks);
        const int hp=clamp_hp(R.hp_in[s]);
        if(!r) {
            const int old=seated[s];
            seated[s]=a;++swaps;any=true;
            Obj x=seat(m,s);
            dm::put32(x,0x3C,static_cast<unsigned>(hp));if(dword(x,0x40)<static_cast<unsigned>(hp))dm::put32(x,0x40,static_cast<unsigned>(hp));
            const int at=sc::row_base(static_cast<int>(row_of_side[s]))+4+k-1;   // HP before round k: the incoming fighter's
            reinterpret_cast<int *>(m+0x60)[at]=hp;blk[at]=hp;dm::put32(x,0x48+static_cast<unsigned>(4+k-1)*4,static_cast<unsigned>(hp));
            dm::hud_guarded(m,s,in,member[s][0]);
            log_event("duel_manual_swap",s|(static_cast<unsigned>(k)<<4)|((blocks&0xF)<<8)|(joined?1u<<16:0u),dm::id_of(in)|(dm::id_of(out)<<16),
                      static_cast<unsigned>(hp)|(static_cast<unsigned>(a)<<8)|(static_cast<unsigned>(old)<<12));
        }
        else log_event("duel_manual_swap",s|(static_cast<unsigned>(k)<<4)|((blocks&0xF)<<8)|(r<<12)|(joined?1u<<16:0u),dm::id_of(in)|(dm::id_of(out)<<16),
                       static_cast<unsigned>(hp)|(static_cast<unsigned>(a)<<8)|(static_cast<unsigned>(seated[s])<<12));
    }
    join_peeked[0]=join_peeked[1]=-1;
    if(any){gauge_refresh(m);dm::bar_dirty=true;}
    else if(cut_shown)gauge_refresh(m);   // the seat's HP changed, the bench did not
    if(on_half[0]>=0 || on_half[1]>=0)duel_digits::publish_sticker(on_half[0],on_half[1],-1);
    if(cells_any && overlay) {
        duel_digits::publish_cells(half_act,cell_won,cell_lost,half_crit,half_special,player_side==left_side?0:1);
        // duel_manual_cells: army left half cell 0 + 1 | cell 1 + 1 << 4 | won bits << 8 | right half the same << 12, value round | block << 8,
        // hex side 0 damage of cell 0 | cell 1 << 8 | side 1's << 16 / << 24
        log_event("duel_manual_cells",static_cast<unsigned>(cell_kind[0][0]+1)|(static_cast<unsigned>(cell_kind[0][1]+1)<<4)|(cell_won[0][0]?1u<<8:0u)|(cell_won[0][1]?1u<<9:0u)|
                  (static_cast<unsigned>(cell_kind[1][0]+1)<<12)|(static_cast<unsigned>(cell_kind[1][1]+1)<<16)|(cell_won[1][0]?1u<<20:0u)|(cell_won[1][1]?1u<<21:0u),
                  static_cast<unsigned>(k)|((blocks&0xFF)<<8),
                  (static_cast<unsigned>(R.r.side[0].cell_damage[0])&255u)|((static_cast<unsigned>(R.r.side[0].cell_damage[1])&255u)<<8)|
                  ((static_cast<unsigned>(R.r.side[1].cell_damage[0])&255u)<<16)|((static_cast<unsigned>(R.r.side[1].cell_damage[1])&255u)<<24));
    }
    if(on_half[0]>=0 || on_half[1]>=0 || text[0])
        log_event("duel_manual_sticker",static_cast<unsigned>(on_half[0]+1)|(static_cast<unsigned>(on_half[1]+1)<<5)|(left_side<<10)|(text[0]?1u<<11:0u),
                  static_cast<unsigned>(k)|((blocks&0xFF)<<8),0);
    if(text[0])caption(text);
}
// Bail-out: the original block and the +0xF1 of every member back, the original pair seated, the window gone (duel_manual_bail army
// why: 9 fault, 0x20 settlement at a release, 0x21 no 합 left at a release, 0x30 settlement at a skip, 0x31 engine at a skip; value block, hex seat HP).
static void bail(Obj m,unsigned why) {
    if(bailed)return;
    const bool was_holding=holding;
    if(was_holding)hold_finish(m,3);
    bailed=true;on=false;holding=hold_due=final_ready=flow_on=false;force_block=nullptr;
    release_window(9);
    if(scene && m==scene) {
        for(unsigned s=0;s<2;++s)
            if(seated[s] && member[s][0] && !dm::swap_in(m,s,member[s][0],blocks)){seated[s]=0;dm::hud_guarded(m,s,member[s][0],member[s][0]);}
        const unsigned state=dword(m,0x4A0);
        put_block(m,orig,state>=0x11);
        for(unsigned r=0;r<2;++r)if(arg_person[r])arg_person[r][0xF1]=saved_f1[r];
        for(unsigned s=0;s<2;++s)for(unsigned i=1;i<kMembers;++i)if(member[s][i])member[s][i][0xF1]=member_f1[s][i];
        if(was_holding && state==0xB)set_state(m,kind_of(orig));   // round 1 of the original block from here
    }
    log_event("duel_manual_bail",why,blocks,seat_hp(m));
}
// The engine's next 합 on stage (its fighters shown); a finished duel is settled first. duel_manual_block: army engine round | finished
// << 8 | computer << 9 | winner << 12 (0xF none, 2 draw) | end reason << 16, value codes side 0 rounds 1-5 (4 bits each) | side 1 << 20,
// hex HP after the 합 side 0 | side 1 << 8 | 투지 side 0 / 2 << 16 | side 1 / 2 << 24.
static void start_block(Obj m,int cmd,int who) {
    block_base=duel.round;
    for(unsigned s=0;s<2;++s)blk_morale[s]=duel.side[s].morale;
    block_n=play_round(cmd,who);
    if(!block_n) {bail(m,0x21);return;}   // no hold follows the end: never expected
    build_block(block_n);
    if(duel.finished && !settle(m)) {bail(m,0x20);return;}
    put_block(m,blk,false);
    show_round(m,1);
    unsigned c0=0,c1=0;
    for(int k=1;k<=kBlockRounds;++k){c0|=(static_cast<unsigned>(row_of(blk,0)[0x10+k])&0xF)<<((k-1)*4);c1|=(static_cast<unsigned>(row_of(blk,1)[0x10+k])&0xF)<<((k-1)*4);}
    log_event("duel_manual_block",(static_cast<unsigned>(duel.round)&0xFF)|(duel.finished?1u<<8:0u)|(cmd<0?1u<<9:0u)|
                  ((duel.finished?static_cast<unsigned>(duel.winner)&0xF:0xFu)<<12)|((static_cast<unsigned>(duel.end_reason)&0xF)<<16),c0|(c1<<20),
              (static_cast<unsigned>(row_of(blk,0)[3])&0xFF)|((static_cast<unsigned>(row_of(blk,1)[3])&0xFF)<<8)|
                  ((static_cast<unsigned>(duel.side[0].morale/2)&0xFF)<<16)|((static_cast<unsigned>(duel.side[1].morale/2)&0xFF)<<24));
    ++blocks;
}
static void original_scene(Obj m) {   // the engine did not start: the original block, manual off for the scene (extras stay away)
    auto_original=true;on=false;hold_due=false;
    put_block(m,orig,false);
    pages(m);
    set_state(m,kind_of(orig));
}
// The join hold (local305, user 「난입할때나오고」): the 합 looked ahead brings in a joiner (duel_manual_script flow_peeks: exact for a
// stance or a 교대). Right away, while the pair rides on: the joiner on its seat (duel_multi swap_in, the HUD, its HP after the join cut
// in the seat and the round-1 cell), its 「난입!」 sticker on its half (the caption without the sticker), the full hold's camera and
// 「확정」. Its 합 plays at this hold's end with the command class looked ahead with (sc::join_command: a stance chosen here, or the
// 교대); a 필살 or 교대 picked here waits for the 합 after (pend). show_round leaves the sticker out when that 합 starts.
// duel_manual_join_hold: army sides joined (bit 0 side 0, bit 1 side 1) | seated now << 4 (per side) | left sticker + 1 << 8 | right +
// 1 << 12 | caption << 16 | engine round << 20 (the 합 done), value joiner id side 0 | side 1 << 16 (0xFFFF none), hex command + 1 |
// seat HP side 0 << 8 | side 1 << 16.
static void enter_join_hold(Obj m,const s11::RoundResult &rr,int cmd,int who) {
    join_hold=true;hold_kind=sc::HoldJoin;++join_holds;
    join_own=rr.side[player_side].join_in>=0;want_hold=sc::HoldGap;
    if(sc::join_plays(cmd,join_own)){pend=cmd;pend_who=who;}   // local626: shown as chosen, still free to change in the hold
    list_open=0;pick=-1;pm_n=0;
    const bool overlay=!duel_digits::broken() && !ov_dead;
    const unsigned left_side=gauge_left_side(m);
    int on_half[2]={-1,-1};
    unsigned joined=0,seated_now=0,ids[2]={65535u,65535u},hps[2]={0,0};
    wchar_t text[256]=L"",name[40],part[96];
    bool any=false;
    for(unsigned s=0;s<2;++s) {
        const int j=rr.side[s].join_in;
        if(j<0 || j>=kMembers || !member[s][j])continue;
        joined|=1u<<s;
        if(!shown[s][j]){shown[s][j]=true;++joins;}
        join_peeked[s]=j;
        Obj in=member[s][j];
        ids[s]=dm::id_of(in)&65535u;
        const int hp=clamp_hp(duel.side[s].f[j].hp-rr.side[s].join_cut);
        hps[s]=static_cast<unsigned>(hp);
        if(j!=seated[s] && !dm::swap_in(m,s,in,blocks)) {
            seated[s]=j;++swaps;any=true;seated_now|=1u<<s;
            Obj x=seat(m,s);
            dm::put32(x,0x3C,static_cast<unsigned>(hp));if(dword(x,0x40)<static_cast<unsigned>(hp))dm::put32(x,0x40,static_cast<unsigned>(hp));
            const int at=sc::row_base(static_cast<int>(row_of_side[s]))+4;   // HP before the 합: the joiner's
            reinterpret_cast<int *>(m+0x60)[at]=hp;blk[at]=hp;dm::put32(x,0x48+4u*4u,static_cast<unsigned>(hp));
            dm::hud_guarded(m,s,in,member[s][0]);
        }
        const unsigned half=s==left_side?0u:1u;
        if(overlay && on_half[half]<0 && duel_digits::sticker_ready(duel_digits::SJoin))on_half[half]=duel_digits::SJoin;
        else {
            name_of(in,name,40);swprintf_s(part,L"%ls 난입!",name);
            if(text[0])wcsncat_s(text,L"   ",_TRUNCATE);
            wcsncat_s(text,part,_TRUNCATE);
        }
    }
    if(any){gauge_refresh(m);dm::bar_dirty=true;}
    if(on_half[0]>=0 || on_half[1]>=0)duel_digits::publish_sticker(on_half[0],on_half[1],-1);
    if(text[0])caption(text);
    hold_start=GetTickCount64();hold_clicked=false;
    hold_refocus();
    poll_arm();
    push_view();
    log_event("duel_manual_join_hold",joined|(seated_now<<4)|(static_cast<unsigned>(on_half[0]+1)<<8)|(static_cast<unsigned>(on_half[1]+1)<<12)|(text[0]?1u<<16:0u)|
                  ((static_cast<unsigned>(duel.round)&0xFF)<<20),ids[0]|(ids[1]<<16),(static_cast<unsigned>(cmd+1)&0xFF)|((hps[0]&0xFF)<<8)|((hps[1]&0xFF)<<16));
}
// The hold ends and its 합 plays (local305). duel_manual_release: army cause (1 확정, 3 자동 turned on in a full hold, 4 no click in a
// full hold within kAutoMs: what is on the next 합 plays, 5 kHoldCapMs: the pick plays, 6 the engine did not start, 7 the hold
// left by the round logic (hold_step), 8 the gap's end, 9 자동: no gap, local308, 10 the 「없음」 gap: no gap, local312) | kind << 4 | join hold << 7 | side camera mode << 8 | turned around << 10 |
// window << 11 | engine round << 12 (the 합 done) | look-ahead << 20 (0 none, 1 no join, 2 join: the join hold begins) | 자동 << 22,
// value frames held | clicks << 16, hex command + 1 (5 bits since rps) | member + 1 << 5 | pending + 1 << 9 | hold ms / 10 << 13 (cap 524287).
// duel_manual_flow (each 합 played from a hold): army engine round of the 합 | kind << 8 | cause << 12 | command + 1 << 16 (5 bits) | 자동
// << 21 | join hold << 22, value hold ms | setup ms << 16 (the last 합's end to this hold), hex the last 합's play ms (each capped at 65535).
// duel_manual_pend_drop: army the pending command, value engine round (a 필살 the engine no longer allows, a 교대 with no member left).
static void release(Obj m,unsigned cause) {
    if(cause==6) {   // the engine did not start (no hold began): the original scene
        log_event("duel_manual_release",6,0,0);
        original_scene(m);return;
    }
    const ULONGLONG now=GetTickCount64();
    const unsigned held_ms=static_cast<unsigned>(now-hold_start);
    const bool was_full=full_hold(),was_join=join_hold;
    const int kind=hold_kind;
    if((cause==1 || cause==5) && pick>=0) {   // the pick goes in (cause 4: dropped)
        if(list_open==1 && pick<5 && duel_digits::kListSpc[pick]>=0){pend=duel_digits::kListSpc[pick];pend_who=-1;}
        else if(list_open==2 && pick<pm_n){pend=s11::CmdSwap;pend_who=pm[pick];}
        else if(list_open==3 && pick==0){pend=sc::kCmdRetreat;pend_who=-1;}   // local306
    }
    list_open=0;pick=-1;
    if(cause==3)auto_used=true;
    int cand[3];
    if((sc::plan_special(pend) && !special_ok(pend)) || (pend==s11::CmdSwap && !swap_cands(cand)) ||
       (sc::plan_retreat(pend) && !retreat_ok())) {   // no longer possible: the stance plays
        log_event("duel_manual_pend_drop",static_cast<unsigned>(pend),static_cast<unsigned>(duel.round),0);
        pend=pend_who=-1;
    }
    int who=-1,cmd=-1;
    auto log_release=[&](unsigned look) {
        const unsigned ms10=held_ms/10<524287u?held_ms/10:524287u;
        log_event("duel_manual_release",(cause&0xF)|((static_cast<unsigned>(kind)&7)<<4)|(was_join?1u<<7:0u)|((side_mode&3)<<8)|(flipped?1u<<10:0u)|(pane?1u<<11:0u)|
                      ((static_cast<unsigned>(duel.round)&0xFF)<<12)|((look&3)<<20)|(auto_on?1u<<22:0u),
                  (hold_frames&0xFFFF)|(clicks<<16),
                  (static_cast<unsigned>(cmd+1)&31u)|((static_cast<unsigned>(who+1)&0xF)<<5)|((static_cast<unsigned>(pend+1)&0xF)<<9)|(ms10<<13));
    };
    unsigned look=0;
    if(was_join) {
        cmd=sc::join_command(pend,join_own,cmd_act);
        if(cmd==s11::CmdSwap){who=pend_who;pend=pend_who=-1;}   // goes in once; any other plan waits for the next 합
    }
    else {
        sc::FlowInput in;in.act=cmd_act;in.pend=pend;in.who=pend_who;in.autoplay=auto_on;
        cmd=sc::flow_command(in,who);
        if(cmd>=0 && cmd==pend)pend=pend_who=-1;   // a pending 필살 / 교대 goes in once
        if(sc::flow_peeks(cmd,false)) {   // the 합 looked ahead on a copy: a join gets its hold first
            s11::Duel probe=duel;
            int c[2]={s11::CmdAi,s11::CmdAi};
            c[player_side]=cmd;
            if(cmd==s11::CmdSwap)probe.swap_pick[player_side]=who;
            const s11::RoundResult rr=s11::step(probe,c);
            look=rr.side[0].join_in>=0 || rr.side[1].join_in>=0?2u:1u;
            if(look==2) {log_release(look);enter_join_hold(m,rr,cmd,who);return;}
        }
    }
    log_release(look);
    holding=false;join_hold=false;
    hold_finish(m,1);
    start_block(m,cmd,who);
    if(bailed)return;
    pages(m);
    set_state(m,kind_of(blk));
    pose_planned=false;pose_plan.on=false;pose_wait[0].on=pose_wait[1].on=false;pose_once[0].on=pose_once[1].on=false;   // the 합 that starts here is planned by its own requests (pose_step)
    flow_on=!duel.finished;t_round_start=now;
    auto cap16=[](unsigned v){return v<65535u?v:65535u;};
    log_event("duel_manual_flow",(static_cast<unsigned>(duel.round)&0xFF)|((static_cast<unsigned>(kind)&7)<<8)|((cause&0xF)<<12)|((static_cast<unsigned>(cmd+1)&31u)<<16)|
                  (auto_on?1u<<21:0u)|(was_join?1u<<22:0u),cap16(held_ms)|(cap16(setup_ms)<<16),cap16(round_ms));
    if(!flow_on) {hide_window(1);return;}   // the duel's last 합: no strip over its end (the scene end releases the window)
    if(was_full)poll_arm();   // the list's plates go away under the cursor
    push_view();
}
static void ride(Obj m) {   // both duelists gallop in place (0x15); the mod moves them (an action change restarts the animation)
    for(unsigned s=0;s<2;++s){Obj x=seat(m,s);if(static_cast<int>(dword(x,0x10))!=kActStill)fn<void(__fastcall *)(Obj,int)>(dm::kAction)(x,kActStill);}
}
// local312: would the gap's 합 bring a join? The release's own decision (a pending 필살 / 교대 / 퇴각 no longer possible plays the
// stance; the command; the look-ahead on a copy) without its side effects, for the 「없음」 gap at its hold's start.
static bool join_ahead() {
    int p=pend,pw=pend_who,cand[3];
    if((sc::plan_special(p) && !special_ok(p)) || (p==s11::CmdSwap && !swap_cands(cand)) || (sc::plan_retreat(p) && !retreat_ok()))p=pw=-1;
    sc::FlowInput in;in.act=cmd_act;in.pend=p;in.who=pw;in.autoplay=auto_on;
    int who=-1;
    const int cmd=sc::flow_command(in,who);
    if(!sc::flow_peeks(cmd,false))return false;
    s11::Duel probe=duel;
    int c[2]={s11::CmdAi,s11::CmdAi};
    c[player_side]=cmd;
    if(cmd==s11::CmdSwap)probe.swap_pick[player_side]=who;
    const s11::RoundResult rr=s11::step(probe,c);
    return rr.side[0].join_in>=0 || rr.side[1].join_in>=0;
}
// duel_manual_hold: army engine round of the next 합 | kind << 8 (sc::HoldKind) | window ok << 11 | heading forced << 12 | 자동 << 13 |
// list << 14, value holds | clicks << 16, hex 투지 player | 투지 computer << 12 | stance player << 24 | stance computer << 28.
static void hold_begin(Obj m) {
    hold_due=false;
    const bool first=!engine_on;
    if(first && !eng_start(m)) {log_event("duel_manual_hold",0xFF,0,0);release(m,6);return;}
    const ULONGLONG now=GetTickCount64();
    setup_ms=t_round_end?static_cast<unsigned>(now-t_round_end):0u;
    round_ms=t_round_end && t_round_start && t_round_end>=t_round_start?static_cast<unsigned>(t_round_end-t_round_start):0u;
    holding=true;hold_frames=0;hold_start=now;++holds;rebuilds=0;hold_clicked=false;join_hold=false;
    list_open=0;pick=-1;pm_n=0;
    hold_kind=sc::next_hold(first,want_hold,auto_on);want_hold=sc::HoldGap;
    int cand[3];
    if(hold_kind==sc::HoldSpecial){if(any_special())open_list(1);else hold_kind=sc::HoldGap;}
    else if(hold_kind==sc::HoldSwap){if(swap_cands(cand))open_list(2);else hold_kind=sc::HoldGap;}
    else if(hold_kind==sc::HoldRetreat){if(retreat_ok())open_list(3);else hold_kind=sc::HoldGap;}   // local306
    {   // the pair as the original seated it (hs_*, untouched): middle, heading (mean of both), each seat in that frame
        Obj a=seat(m,0),b=seat(m,1);
        const float ha=dm::flt(a,0xF0),hb=dm::flt(b,0xF0);
        hs_h=ph0=ph=std::atan2(std::sin(ha)+std::sin(hb),std::cos(ha)+std::cos(hb));
        hs_cx=pc_x=(dm::flt(a,0xC0)+dm::flt(b,0xC0))*0.5f;hs_cz=pc_z=(dm::flt(a,0xC8)+dm::flt(b,0xC8))*0.5f;
        float fx,fz;dir_of(hs_h,fx,fz);
        heading_forced=false;
        for(unsigned s=0;s<2;++s) {
            Obj x=seat(m,s);
            const float dx=dm::flt(x,0xC0)-pc_x,dz=dm::flt(x,0xC8)-pc_z;
            hs_f[s]=dx*fx+dz*fz;hs_l[s]=dx*fz-dz*fx;hs_dh[s]=wrap_pi(dm::flt(x,0xF0)-hs_h);
            if(std::fabs(hs_dh[s])>kSameHeading)heading_forced=true;   // not riding the same way: the ride eases both to one heading
        }
        // local452 (user 「원래는 플레이어가 안쪽으로해서 오른쪽으로 달리던 화면」, always screen-right with the player inner): the combat
        // camera stands on the player's side; a player whose hs_l is positive would get side -1 and run the pair screen-left (local457:
        // the sign the game showed, sc::kCcSide); both turn around where they stand (local298's turn): the travel reverses. The turn is
        // at the hold's cut (heading forced: the ride takes the new heading at once). duel_manual_turn: army side, value the player's
        // seat hs_l + 32768. local456 turned on the other sign (every hold of its run, hs_l -140), which put the holds screen-left.
        if(mod_features.duel_relay_cam && hs_l[player_side]>sc::kCcSideMin) {
            log_event("duel_manual_turn",player_side,enc_i16(hs_l[player_side]),0);
            hs_h=ph0=ph=wrap_pi(hs_h+kPi);
            for(unsigned s=0;s<2;++s){hs_f[s]=-hs_f[s];hs_l[s]=-hs_l[s];hs_dh[s]=wrap_pi(hs_dh[s]-kPi);}
            heading_forced=true;
        }
        memcpy(off_f,hs_f,sizeof off_f);memcpy(off_l,hs_l,sizeof off_l);memcpy(off_dh,hs_dh,sizeof off_dh);
    }
    side_mode=0;side_wait=true;gap_shifted=false;gap_left_ms=0;verify_due=flipped=orig_ok=false;ride_t=0.0f;side_tries=eye_clamps=ground_misses=0;qpc_last.QuadPart=0;
    fol_f_ok=fol_written=fol_stopped=dec_ok=false;fol_frames=fol_off=ride_frames=0;ride_len=0.0f;ride_dmin=1e9f;ride_dmax=-1e9f;
    // local308 (user 「자동 버튼 누르면 끝까지 쭈욱 가는거야 짧은대기없이 교체 난입 다 포함해서 자연스럽게」): while 자동 plays, no gap: the next
    // 합 plays from the seats at once (release cause 9). The engine's own 교대 / 난입 show as their 합 starts (no look-ahead under
    // 자동, so no join hold); a stance / 필살 / 교대 / 자동 press stops 자동 and the holds come back. The 합-to-합 cut is the dissolve
    // (duel_digits, local308).
    if(hold_kind==sc::HoldGap && auto_on && !first) {++auto_flows;release(m,9);return;}
    // local312 (user 「중간에 넣은 짧은대기 빼고 스피디하게 진행하는거 테스트 해보고 싶어」): the installer's 「없음」 plays the next 합 at
    // once as 자동 does (release cause 10), unless that 합 brings a join (join_ahead: the release's own look-ahead): then the gap
    // begins as usual (camera, window) and ends on its first poll, so the join hold starts from a set-up hold as with a short gap.
    if(hold_kind==sc::HoldGap && !first && sc::gap_none(mod_features.duel_relay_gap) && !join_ahead()) {++auto_flows;release(m,10);return;}
    ride(m);
    hold_ride(m);   // the camera from this first frame when the original's block is there (the turn-around is this cut)
    const bool full=hold_kind!=sc::HoldGap;
    unsigned w=0;
    if(!pane){poll_arm();w=build_guarded();}   // the first hold (or after a release of the owner's panes)
    else {if(full)poll_arm();push_view();}     // a gap keeps the strip under the cursor: a press begun in the 합 still counts
    if(full)++full_holds;else ++gap_holds;
    const s11::Side &me=duel.side[player_side],&cpu=duel.side[player_side^1u];
    log_event("duel_manual_hold",(static_cast<unsigned>(duel.round+1)&0xFF)|((static_cast<unsigned>(hold_kind)&7)<<8)|(w?0u:1u<<11)|(heading_forced?1u<<12:0u)|
                  (auto_on?1u<<13:0u)|((static_cast<unsigned>(list_open)&3)<<14),holds|(clicks<<16),
              (static_cast<unsigned>(me.morale)&0xFFF)|((static_cast<unsigned>(cpu.morale)&0xFFF)<<12)|((static_cast<unsigned>(me.stance)&0xF)<<24)|
                  ((static_cast<unsigned>(cpu.stance)&0xF)<<28));
}
// A gap hold becomes a full one (local305, 필살 / 교대 pressed in it, user 「필살버튼 누를때 나오는거야」): its list, 「확정」, the full
// hold's camera, the clock from now (a gap turned full counts in both duel_manual_scene2 counters).
static void hold_full(int kind) {
    hold_kind=kind;open_list(kind==sc::HoldSpecial?1:kind==sc::HoldRetreat?3:2);
    hold_start=GetTickCount64();hold_clicked=false;++full_holds;
    hold_refocus();
}
// duel_manual_click: army node (2-7 actions, 8 필살, 9 교대, 10 자동, 11 확정, 12-17 list places) | path << 8 (1 native, 2 poll on the
// control rectangle, 3 poll on our geometry; nodes here: 2-6 actions, 7 필살, 8 교대 / 퇴각, 9 자동, 10 확정, 11-16 the list) | kind << 12 (7 between holds) | list << 15, value frames held, hex action | pending + 1
// << 4 | wanted hold << 8 | 자동 << 11 | pick + 1 << 12 | clicks << 16.
static void on_click(Obj m,int n,unsigned path) {
    hold_clicked=true;++clicks;
    const bool full=full_hold();
    bool rearm=false;
    const int ret=n==NSwapBtn?ret_state():0;   // local306: the 교대 place pressed as 퇴각
    if(n>=NSt0 && n<NSt0+sc::kActs){rearm=full && list_open;cmd_act=n-NSt0;auto_on=false;plan_clear();}   // local625: the last press is the next 합
    else if(n==NSwapBtn && ret==3) {}   // 퇴각 short of 투지 (a disabled button takes no click; a poll on its plate might)
    else if(n==NSpcBtn || n==NSwapBtn) {
        const int want=n==NSpcBtn?sc::HoldSpecial:ret?sc::HoldRetreat:sc::HoldSwap,which=n==NSpcBtn?1:ret?3:2;
        const sc::Press press=sc::press_plan(press_set(which));
        if(press.set) {
            auto_on=false;want_hold=sc::HoldGap;
            if(join_hold && join_own && which==2){rearm=list_open!=0;list_open=0;pick=-1;want_hold=want;}   // the 합 after the joiner's: its list then, with the members of then
            else if(!press.list){rearm=full && list_open;list_open=0;pick=-1;}   // nothing to choose: it plays next
            else if(full){open_list(which);rearm=true;}
            else if(holding){hold_full(want);rearm=true;}   // a gap: the full hold now
            else want_hold=want;   // during a 합: the list at the hold after it
        }
    }
    else if(n==NAutoBtn) {
        auto_on=!auto_on;
        if(auto_on)plan_clear();   // the computer plays: nothing waits
    }
    else if(n>=NList && n<NList+6 && full) {
        const int k=n-NList;
        if(k==5){plan_clear();rearm=true;}   // 「돌아가기」: the action again
        else if(list_open==1 && duel_digits::kListSpc[k]>=0 && special_ok(duel_digits::kListSpc[k])){pick=k;pend=duel_digits::kListSpc[k];pend_who=-1;}
        else if(list_open==2 && k<pm_n){pick=k;pend=s11::CmdSwap;pend_who=pm[k];}
        else if(list_open==3 && k==0 && retreat_ok()){pick=0;pend=sc::kCmdRetreat;pend_who=-1;}
    }
    log_event("duel_manual_click",static_cast<unsigned>(n)|(path<<8)|((holding?static_cast<unsigned>(hold_kind)&7:7u)<<12)|((static_cast<unsigned>(list_open)&3)<<15),hold_frames,
              (static_cast<unsigned>(cmd_act)&0xF)|((static_cast<unsigned>(pend+1)&0xF)<<4)|((static_cast<unsigned>(want_hold)&7)<<8)|(auto_on?1u<<11:0u)|
                  ((static_cast<unsigned>(pick+1)&0xF)<<12)|(clicks<<16));
    if(n==NOk && full){release(m,1);return;}
    if(n==NAutoBtn && auto_on && full){release(m,3);return;}
    if(rearm)poll_arm();   // the plates under the cursor changed (a list opened or closed)
    push_view();
}
// duel_manual_hold_probe (held frames 1, 30, 60, 120, 300, 600): army frame | side camera mode << 16 | clip << 18 | turned around <<
// 19, value turn from the hold-start heading in degrees + 1000 | eye clamps << 16, hex camera centre x | z << 16 (stage +0x5D0, whole
// units, low 16 bits).
static void hold_step(Obj m,unsigned state,unsigned round) {
    if(state!=0xB || round!=1) {   // anything else: the round logic takes over (a skip goes through end_sync)
        const bool was_full=full_hold();
        holding=false;join_hold=false;list_open=0;pick=-1;hold_finish(m,2);
        log_event("duel_manual_release",7|((static_cast<unsigned>(hold_kind)&7)<<4),hold_frames|(clicks<<16),state|(round<<8));
        if(was_full)poll_arm();
        push_view();
        return;
    }
    ++hold_frames;
    dm::flt(m,0x4B0)=0.0f;
    ride(m);
    hold_ride(m);
    for(unsigned f:kProbe)
        if(hold_frames==f) {
            Obj st=dm::stage_obj();
            constexpr unsigned kLow16=65535;   // low 16 bits of the camera centre; all ones = no stage object
            const unsigned cx=st?static_cast<unsigned>(static_cast<int>(dm::flt(st,0x5D0)))&kLow16:kLow16,cz=st?static_cast<unsigned>(static_cast<int>(dm::flt(st,0x5D8)))&kLow16:kLow16;
            log_event("duel_manual_hold_probe",f|((side_mode&3)<<16)|(st && pointer(st,0x5C8)?1u<<18:0u)|(flipped?1u<<19:0u),
                      (static_cast<unsigned>(static_cast<int>(wrap_pi(ph-hs_h)*180.0f/kPi)+1000)&0xFFFF)|((eye_clamps&0xFFFF)<<16),cx|(cz<<16));
        }
    if(!pane && (!dm::bar_dirty || dm::bar_failed) && rebuilds<kRebuilds){++rebuilds;build_guarded();}
    ov_check();
    unsigned path=0;
    const int n=take_click(path);
    if(n>=0) {on_click(m,n,path);if(!holding)return;}
    const unsigned long long waited=GetTickCount64()-hold_start;
    if(hold_kind==sc::HoldGap) {if(waited>=gap_len())release(m,8);return;}   // local305: the gap rides its length (local308: installer), no click needed
    if(!hold_clicked && waited>=kAutoMs) {++autos;release(m,4);return;}
    if(waited>=kHoldCapMs) {++autos;release(m,5);return;}
}
// Between holds once a 합 was played (local305): the strip stays up and takes clicks for the 합 after the one on stage (a waiting-bar
// rebuild that took the owner's panes builds it again).
static void flow_step(Obj m) {
    if(!pane && (!dm::bar_dirty || dm::bar_failed) && rebuilds<kRebuilds){++rebuilds;build_guarded();}
    ov_check();
    unsigned path=0;
    const int n=take_click(path);
    if(n>=0)on_click(m,n,path);
}
// 기합 (local311, user 「배포 끝나고 기합에 따로거는 모션 그거 꺼줘 로컬에는」): no pose of its own any more. local295-310 set the
// unused action 0x14 on its duelist at state 0xB of its round; 37D930 moves 0x0C (the charge) along the heading but never 0x14,
// so the shouter stopped mid-charge and the pair met off their marks (MANUAL_DUEL 10-16). 기합 shows by its sticker and caption.

// ---- scene decision ----
// duel_manual_begin: army why (0 relay, 1 no presentation, 2 no entry snapshot, 3 duel_multi round / effect / damage / 일격 hooks
// missing, 4 no UI owner row, 5 block changed since the entry, 6 arg rows, 7 persons, 8 +0xF1 changed since the entry, 0x11 win/loss
// pair, 0x12 일격 (the original scene), 0x13 start HP) | player row << 8, value ids row 0 << 16 | row 1, hex start HP row 0 | row 1
// << 8 | original final HP row 0 << 16 | row 1 << 24.
static void decide(Obj m) {
    if(dword(m,0x4A0)<2 || !pointer(seat(m,0),dm::kModel) || !pointer(seat(m,1),dm::kModel))return;   // as duel_multi after()
    decided=true;
    const int prow=static_cast<int>(dword(m,0x3C));
    unsigned why=0;
    if(prow<0 || prow>1)why=1;
    else if(!entry_ok || entry_serial!=dm::scene_serial)why=2;
    else if(!dm::hooks_all || !dm::damage_hooked || !dm::onehit_hooked)why=3;
    else if(!dm::bar_registered)why=4;
    else if(memcmp(orig,m+0x60,sizeof orig))why=5;
    else if(!sc::valid_pair(orig))why=0x11;
    else if(orig[2])why=0x12;
    else {
        for(unsigned s=0;s<2;++s)row_of_side[s]=dword(seat(m,s),0xA4);
        if(row_of_side[0]>1 || row_of_side[1]>1 || row_of_side[0]==row_of_side[1])why=6;
        else {
            for(unsigned s=0;s<2;++s)side_of_row[row_of_side[s]]=s;
            for(unsigned r=0;r<2 && !why;++r)
                if(!valid(arg_person[r]) || pointer(m,0x20+r*8)!=arg_person[r] || pointer(seat(m,side_of_row[r]),0xB0)!=arg_person[r])why=7;
            for(unsigned r=0;r<2 && !why;++r)if(static_cast<unsigned char>(arg_person[r][0xF1])!=saved_f1[r])why=8;
            for(unsigned r=0;r<2 && !why;++r){const int hp=orig[sc::row_base(static_cast<int>(r))+2];if(hp<1 || hp>100)why=0x13;}
        }
    }
    log_event("duel_manual_begin",why|((static_cast<unsigned>(prow)&0xF)<<8),(dm::id_of(arg_person[0])<<16)|dm::id_of(arg_person[1]),
              (static_cast<unsigned>(orig[sc::row_base(0)+2])&0xFF)|((static_cast<unsigned>(orig[sc::row_base(1)+2])&0xFF)<<8)|
              ((static_cast<unsigned>(orig[sc::row_base(0)+3])&0xFF)<<16)|((static_cast<unsigned>(orig[sc::row_base(1)+3])&0xFF)<<24));
    // local621 (user 「첫합에 일격에 낙마하면 카메라 구도가 … 이상해져버려 이럴떄는 원작 재생으로 가자」): the original 일격 scene keeps the
    // original camera. The combat camera of local452 for it (oh_scene) is no longer set, so cc_oh is false for every scene.
    if(why)return;
    scene=m;on=true;hold_due=true;player_side=side_of_row[prow];
    const int hp[2]={orig[sc::row_base(static_cast<int>(row_of_side[0]))+2],orig[sc::row_base(static_cast<int>(row_of_side[1]))+2]};
    neutral(blk,hp);
    put_block(m,blk,false);   // before state 7 seats the clash HP from row +4
}
// duel_manual_end (first state >= 0x11): army block | finished before << 4 | original << 5 | holding << 6 | bailed << 7 | state 0x11
// restarted << 8 | computer rounds << 12, value seat HP, hex state | engine rounds << 8 | winner << 16.
static void end_sync(Obj m) {
    if(ended)return;
    ended=true;
    const bool was_holding=holding,done=final_ready;
    if(was_holding)hold_finish(m,4);
    holding=hold_due=flow_on=join_hold=false;list_open=0;pick=-1;
    if(cap_want || cap_shown)hide_window(2);   // the end caption stays until it is due (the scene end releases the owner)
    else release_window(2);
    const unsigned state=dword(m,0x4A0);
    bool restart=false;
    unsigned extra=0;
    if(on && !bailed && !auto_original && !final_ready) {   // a skip: the rest at once as 자동 plays it (CmdAi for both, joins / 교대 / 필살 in step(); user: the original buttons stay)
        if(!engine_on && !eng_start(m))bail(m,0x31);
        else {
            for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i)pre_hp[s][i]=duel.side[s].f[i].hp;
            while(!duel.finished && extra<64){const int cmd[2]={s11::CmdAi,s11::CmdAi};eng_round(cmd,rounds[0]);++extra;}
            const int hp[2]={clamp_hp(s11::current(duel,0).hp),clamp_hp(s11::current(duel,1).hp)};
            neutral(blk,hp);
            if(!settle(m))bail(m,0x30);
            else {
                for(unsigned s=0;s<2;++s) {
                    const int a=duel.side[s].active;
                    if(a!=seated[s] && member[s][a] && !dm::swap_in(m,s,member[s][a],blocks)){seated[s]=a;shown[s][a]=true;dm::hud_guarded(m,s,member[s][a],member[s][0]);}
                }
                put_block(m,blk,true);
                gauge_refresh(m);
                end_caption(m);
                if(state==0x11){set_state(m,0x11);restart=true;}
            }
        }
    }
    log_event("duel_manual_end",(blocks&0xF)|(done?1u<<4:0u)|(auto_original?1u<<5:0u)|(was_holding?1u<<6:0u)|(bailed?1u<<7:0u)|(restart?1u<<8:0u)|((extra&0xFF)<<12),
              seat_hp(m),(state&0xFF)|((static_cast<unsigned>(duel.round)&0xFF)<<8)|((static_cast<unsigned>(duel.winner)&0xFF)<<16));
}

// ---- dispatch (duel_multi hooks) ----
// duel_manual_state: army state | round << 8 | holding << 12 | hold kind << 13 | engine round << 16, value frames held, hex 합 played
// from holds. Up to kStateLogs per scene.
// The duel motion bind (local618, sc::kBindIds; tools/motion/duelbind.py, put in by the installer: SplitManage Get-MotionBindPlan):
// the index 0002\KIDSSystemResource.rdb entry of the person motion sets points to our bank file, where every set has the ids act_pose's
// bound table asks for. Read once a process from the game's own files (the game is closed while the installer changes them). Not
// bound (a game update put the index back, another mod's index, a package without the bind): act_pose keeps to the ids every set has.
// duel_manual_bind: army bound | reason << 4 (0 bound, 1 no index file, 2 not an index, 3 no entry, 4 another bank or size, 5 no bank
// file), value index entries read, hex bank | record size << 8.
static int bind_state=-1;
static bool motion_bound() {
    if(bind_state>=0)return bind_state==1;
    bind_state=0;
    constexpr unsigned kTail=48;
    unsigned reason=1,entries=0,bank=0,size=0;
    wchar_t path[MAX_PATH+kTail];
    const DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);
    wchar_t *cut=n && n<MAX_PATH?wcsrchr(path,L'\\'):nullptr;
    if(cut) {
        wcscpy_s(cut+1,kTail,L"0002\\KIDSSystemResource.rdb");
        HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f!=INVALID_HANDLE_VALUE) {
            LARGE_INTEGER len{};
            reason=2;
            if(GetFileSizeEx(f,&len) && len.QuadPart>=0x40 && len.QuadPart<=(32ll<<20)) {
                const DWORD want=static_cast<DWORD>(len.QuadPart);
                unsigned char *d=static_cast<unsigned char *>(HeapAlloc(GetProcessHeap(),0,want));
                DWORD got=0;
                if(d && ReadFile(f,d,want,&got,nullptr) && got==want && !memcmp(d,"_DRK0000",8)) {
                    reason=3;
                    unsigned at=0;
                    memcpy(&at,d+8,4);
                    while(at<got && got-at>=40 && !memcmp(d+at,"IDRK0000",8)) {
                        unsigned esize=0,ktid=0;
                        memcpy(&esize,d+at+8,4);
                        if(esize<40 || esize>got-at)break;
                        ++entries;
                        memcpy(&ktid,d+at+36,4);
                        if(ktid==sc::kBindKtid) {   // its locator text at the entry's end: offset@size#bank (hex)
                            unsigned long long loc=0;
                            memcpy(&loc,d+at+16,8);
                            reason=4;
                            if(loc && loc<=esize-40) {
                                const unsigned char *t=d+at+esize-static_cast<unsigned>(loc),*end=d+at+esize;
                                unsigned v[3]={0,0,0},k=0;
                                bool ok=true;
                                for(;t<end && *t;++t) {
                                    const unsigned char c=*t;
                                    if(c=='@' || c=='#'){if(++k>2){ok=false;break;}continue;}
                                    const unsigned digit=c>='0' && c<='9'?c-'0':c>='a' && c<='f'?c-'a'+10u:16u;
                                    if(digit>15u){ok=false;break;}
                                    v[k]=v[k]*16u+digit;
                                }
                                size=v[1];bank=v[2];
                                if(ok && k==2 && v[0]==0 && size==sc::kBindRecord && bank==sc::kBindBank)reason=5;
                            }
                            break;
                        }
                        at+=(esize+3u)&~3u;
                    }
                }
                if(d)HeapFree(GetProcessHeap(),0,d);
            }
            CloseHandle(f);
        }
        if(reason==5) {
            wcscpy_s(cut+1,kTail,L"0002\\KIDSSystemResource.rdb.bin30");
            WIN32_FILE_ATTRIBUTE_DATA info{};
            if(GetFileAttributesExW(path,GetFileExInfoStandard,&info) && !(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) && !info.nFileSizeHigh &&
               info.nFileSizeLow>=sc::kBindRecord) {
                wcscpy_s(cut+1,kTail,L"0002\\RRPreview.rdb.bin30");   // the retimed clips (local619)
                if(GetFileAttributesExW(path,GetFileExInfoStandard,&info) && !(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) {reason=0;bind_state=1;}
            }
        }
    }
    log_event("duel_manual_bind",(bind_state==1?1u:0u)|(reason<<4),entries,bank|(size<<8));
    return bind_state==1;
}
// The clip the seat shows from now on (a request of its slot fired, the original's or ours): pose_step ends it after one play.
static void once_note(unsigned s,Obj x,Obj e,const void *req,int id) {
    PoseOnce &o=pose_once[s&1u];
    const int len=sc::pose_len(id);
    o.on=len>0;
    if(!o.on)return;
    o.seat=x;o.entry=e;o.id=id;o.at=pose_clock+static_cast<float>(len-sc::kPoseOnceLead);
    memcpy(o.req,req,sizeof o.req);
}
// ---- action poses (user 2026-12-11 「원작일기토 -> 새로운자세추가 -> 릴레이일기토에 연결」, rps 「가위 바위 보구조」; sc::act_pose) ----
// The original's slot (seat +0x138: slot id, request list +8, count +0x10) runs its requests in 37D810 on the seat timer +0x128: a
// request (vtable, kind +8, start frame +12, loop +16, period +20, value +24) fires on the tick whose timer before the step lies in
// [start, start + step). A person request (kind 1) only stores its id: 375B20 writes seat +0x28 = id, +0x30 = 1.0. This step runs
// after the scene tick, sees which person request of each seat fired on it in a 합 (states 0xB..0xE) and, when that side's action
// gives another id, fires a copy of that same request with the other id through the request's own vtable slot, the way 37D810 calls
// it (argument seat +0x140): the original writes the field. local545 did this for the player's seat only (막기 seen in game); rps
// does both seats so the computer's pick reads on screen too.
static bool pose_seat(Obj m,unsigned s,unsigned state,unsigned round,PoseHit &hit) {
    Obj x=seat(m,s);
    PoseSeen &seen=pose_seen[s&1u];
    if(state<11 || state>14 || round<1 || round>static_cast<unsigned>(block_n) || !x) {seen={nullptr,0.0f};return false;}
    Obj e=pointer(x,0x138);
    const float t=*reinterpret_cast<const float *>(x+0x128);
    const bool fresh=e!=seen.entry || t<seen.timer;
    const float before=fresh?0.0f:seen.timer;
    seen={e,t};
    if(!e)return false;
#ifndef NO_RUNTIME_LOG
    {   // duel_manual_kind (local617, user 「일기토가 어느무장에게 어떻게 자료를 묶어주는지 함수를 불러서 확인하면」): which of the 25 person
        // motion sets this fighter's model has. 1C9B70 reads the number at model +0x40 -> +0x14 (0..24); the sets are the KIDS lists of
        // object 2082ad97 (12 of them hold the 21 duel ids only, 13 hold 42 or more; docs/MANUAL_DUEL.md 10-26). Once per seated fighter:
        // army side | member slot << 4 | set number << 8 | person channel flag (model +0x88 +0x2C) << 16 | player side << 24,
        // value officer id | person channel id (model +0x88 +0x24) << 16, hex model +0x40 -> +0x10
        Obj model=pointer(x,dm::kModel),info=model?pointer(model,0x40):nullptr;
        const int a=seated[s&1u];
        const unsigned who=a>=0 && a<kMembers?dm::id_of(member[s&1u][a]):0u;
        if(info && kind_seen[s&1u]!=who+1u) {
            kind_seen[s&1u]=who+1u;
            log_event("duel_manual_kind",s|((static_cast<unsigned>(a)&15u)<<4)|((dword(info,0x14)&255u)<<8)|((dword(model,0x88+0x2C)&255u)<<16)|(player_side<<24),
                      who|((dword(model,0x88+0x24)&0xFFFFu)<<16),dword(info,0x10));
        }
    }
#endif
    const unsigned count=dword(e,0x10);
    Obj list=pointer(e,8);
    if(!list || count>8)return false;
    const Round &now=rounds[round-1];
    const bool hurt=now.r.side[s^1u].damage>0;
    const int act=now.r.side[s].act;   // -1: a 필살 합 (the original 회심 scene's own requests)
    for(unsigned i=0;i<count;++i) {
        Obj q=pointer(list,i*8u);
        if(!q || dword(q,8)!=1 || dword(q,16)!=0)continue;
        const float start=static_cast<float>(dword(q,12));
        if(!(start<=before && before<start+(t-before)))continue;   // 37D810 fired it on this tick
        const int id=static_cast<int>(dword(q,24)),to=act<0?-1:sc::act_pose(act,id,hurt,now.r.side[s].dodged,motion_bound(),now.r.side[s^1u].act,now.r.side[s].cut);
        once_note(s,x,e,q,id);
        if(act<0 && state==0xE && (id==sc::kPoseHeavy0 || id==sc::kPoseHeavy1) && motion_bound()) {   // pose_step shows the stance until then
            PoseWait &w=pose_late[s];
            w.on=true;w.seat=x;w.entry=e;w.id=id==sc::kPoseHeavy0?sc::kPoseHeavyB0:sc::kPoseHeavyB1;w.at=pose_clock+sc::kPoseLateHeavy;
            memcpy(w.req,q,sizeof w.req);
            pose_once[s].at=pose_clock;   // the stance on this tick
        }
#ifndef NO_RUNTIME_LOG
        // duel_manual_req (local615, the scenes whose requests act_pose does not know): army as duel_manual_pose, value original id |
        // slot id << 16 | start frame << 24, hex the block
        if(to<0 && id!=sc::kPoseStance0 && id!=sc::kPoseStance1 && req_logs<kReqLogs) {   // local621: the stance requests are known (9 / 11)
            ++req_logs;
            log_event("duel_manual_req",(static_cast<unsigned>(act)&15u)|(s<<4)|(hurt?32u:0u)|(player_side<<6)|((state&255u)<<8)|((round&255u)<<16),
                      (static_cast<unsigned>(id)&255u)|((dword(e,0)&255u)<<16)|((dword(q,12)&255u)<<24),blocks);
        }
#endif
        if(act<0 || !sc::pose_known(id) || hit.q)continue;   // the attack / reaction request: one a seat a tick
        hit={q,e,id,to,act,hurt};
    }
    return hit.q!=nullptr;
}
// Fires a copy of an original request with another id through the request's own vtable slot, the way 37D810 calls it (argument
// seat +0x140): the original writes the seat's motion field.
static void pose_fire(Obj x,const void *req,int id) {
    alignas(16) unsigned char copy[32];
    memcpy(copy,req,sizeof copy);
    *reinterpret_cast<unsigned *>(copy+24)=static_cast<unsigned>(id);
    using Fire=void(__fastcall *)(void *,void *);
    const Fire fire=*reinterpret_cast<const Fire *>(*reinterpret_cast<unsigned char *const *>(copy)+8);
    fire(copy,x+0x140);
    ++pose_fired;pose_back_seat=x;pose_back_id=id;
}
// One step after the scene tick. A 합 with a long clip is planned once (sc::pose_plan, local618): a clip that must start late is
// fired when its frame comes (until then its rider shows sc::pose_meanwhile); the state timer +0x4B0 waits the way a hold keeps it
// (at 0 there, at sc::kPoseHoldPre / kPoseHoldPost here: 377350 has no timer mark but the hit at 30 and the end) so the scene's
// hit lands on the strike and the 합 ends after the clip. Left at once when the state leaves 0xB or a hold is on.
// duel_manual_plan: army delay side 0 | delay side 1 << 8 | planned << 16 | bound << 17 | engine round << 20, value hit frame | end
// frame << 16, hex id side 0 | id side 1 << 8. duel_manual_plan_end: army frames the planned 합 took, value ticks the timer was kept,
// hex the state after it.
static void pose_step(Obj m,unsigned state,unsigned round) {
#ifndef NO_RUNTIME_LOG
    if(pose_back_seat && pose_logs<kPoseLogs) {
        // duel_manual_pose_back: army wanted id | seat +0x24 << 8 (low byte) | seat +0x28 << 16 (low byte), value state | round << 8
        ++pose_logs;
        log_event("duel_manual_pose_back",(static_cast<unsigned>(pose_back_id)&255u)|((dword(pose_back_seat,0x24)&255u)<<8)|((dword(pose_back_seat,0x28)&255u)<<16),
                  (state&255u)|((round&255u)<<8),0);
    }
#endif
    pose_back_seat=nullptr;
    {   // the clock of the clips: wall time in frames (a pause counts one frame)
        LARGE_INTEGER t;QueryPerformanceCounter(&t);
        if(!qpc_freq.QuadPart)QueryPerformanceFrequency(&qpc_freq);
        float dt=1.0f/60.0f;
        if(pose_qpc.QuadPart && qpc_freq.QuadPart)dt=static_cast<float>(static_cast<double>(t.QuadPart-pose_qpc.QuadPart)/static_cast<double>(qpc_freq.QuadPart));
        pose_qpc=t;
        if(dt<0.0f || dt>0.25f)dt=1.0f/60.0f;
        pose_clock+=dt*60.0f;
    }
    if(state<9 || state>14)pose_once[0].on=pose_once[1].on=false;   // local624: a clip that outlasts its 합 ends in the gap too
    if(state!=0xE)pose_late[0].on=pose_late[1].on=false;
    if(state!=0xB || holding) {
#ifndef NO_RUNTIME_LOG
        if(pose_plan.on && pose_logs<kPoseLogs){++pose_logs;log_event("duel_manual_plan_end",static_cast<unsigned>(pose_elapsed),pose_waits,state);}
#endif
        pose_planned=false;pose_plan.on=false;pose_wait[0].on=pose_wait[1].on=false;
    }
    PoseHit hit[2]{};
    const bool a0=pose_seat(m,0,state,round,hit[0]),a1=pose_seat(m,1,state,round,hit[1]);
    const bool bound=motion_bound();
    float &timer=dm::flt(m,0x4B0);
    if((a0 || a1) && state==0xB && !holding && !pose_planned && round>=1 && round<=static_cast<unsigned>(block_n)) {
        pose_planned=true;pose_waits=0;
        const Round &r=rounds[round-1];
        int ids[2];
        for(unsigned s=0;s<2;++s) {
            if(hit[s].q){ids[s]=hit[s].to>=0?hit[s].to:hit[s].id;continue;}
            // no request of this seat on this tick: what its action gives on its side's attack request
            const int own=sc::pose_side(hit[s^1u].id)?sc::kPoseAttack0:sc::kPoseAttack1;
            const int to=r.r.side[s].act<0?-1:sc::act_pose(r.r.side[s].act,own,r.r.side[s^1u].damage>0,r.r.side[s].dodged,bound,r.r.side[s^1u].act,r.r.side[s].cut);
            ids[s]=to>=0?to:own;
        }
        pose_plan=sc::pose_plan(ids);pose_elapsed=pose_last=timer;
#ifndef NO_RUNTIME_LOG
        if(pose_logs<kPoseLogs) {
            ++pose_logs;
            log_event("duel_manual_plan",(static_cast<unsigned>(pose_plan.delay[0])&255u)|((static_cast<unsigned>(pose_plan.delay[1])&255u)<<8)|(pose_plan.on?1u<<16:0u)|
                          (bound?1u<<17:0u)|((static_cast<unsigned>(duel.round)&255u)<<20),
                      static_cast<unsigned>(pose_plan.hit)|(static_cast<unsigned>(pose_plan.end)<<16),(static_cast<unsigned>(ids[0])&255u)|((static_cast<unsigned>(ids[1])&255u)<<8));
        }
#endif
    }
    const bool planned=pose_plan.on && state==0xB;
    for(unsigned s=0;s<2;++s) {
        const PoseHit &h=hit[s];
        if(!h.q)continue;
        Obj x=seat(m,s);
        const int delay=planned?pose_plan.delay[s]:0,late=h.to>=0?h.to:h.id;
        int fired=-1;
        if(delay>0) {
            PoseWait &w=pose_wait[s];
            w.on=true;w.seat=x;w.entry=h.e;w.id=late;w.at=static_cast<float>(delay);
            memcpy(w.req,h.q,sizeof w.req);
            fired=sc::pose_meanwhile(h.act,h.id,bound);
            pose_fire(x,h.q,fired);
        } else if(h.to>=0){fired=h.to;pose_fire(x,h.q,fired);}
        if(fired>=0)once_note(s,x,h.e,h.q,fired);
#ifndef NO_RUNTIME_LOG
        // duel_manual_pose: army action | side << 4 | hurt << 5 | player side << 6 | state << 8 | round << 16, value original id | id
        // fired now << 8 | slot id << 16 | the id fired late << 24 (0 none), hex fires so far | frames it waits << 16
        if(fired>=0 && pose_logs<kPoseLogs) {
            ++pose_logs;
            log_event("duel_manual_pose",static_cast<unsigned>(h.act)|(s<<4)|(h.hurt?32u:0u)|(player_side<<6)|((state&255u)<<8)|((round&255u)<<16),
                      (static_cast<unsigned>(h.id)&255u)|((static_cast<unsigned>(fired)&255u)<<8)|((dword(h.e,0)&255u)<<16)|(delay>0?(static_cast<unsigned>(late)&255u)<<24:0u),
                      pose_fired|(static_cast<unsigned>(delay)<<16));
        }
#endif
    }
    if(planned) {
        const float step=timer-pose_last;
        if(step>0.0f && step<static_cast<float>(sc::kPoseHit))pose_elapsed+=step;
        for(unsigned s=0;s<2;++s) {   // a clip that starts late (before the one-play check: it replaces the waiting pose)
            PoseWait &w=pose_wait[s];
            if(!w.on || pose_elapsed<w.at)continue;
            w.on=false;
            if(pointer(w.seat,0x138)==w.entry){pose_fire(w.seat,w.req,w.id);once_note(s,w.seat,w.entry,w.req,w.id);}   // its slot is still the 합's (a fall at the hit takes the seat)
        }
    }
    for(unsigned s=0;s<2;++s) {   // local624: the strike of a 급소 scene
        PoseWait &w=pose_late[s];
        if(!w.on || pose_clock<w.at)continue;
        w.on=false;
        if(pointer(w.seat,0x138)==w.entry){pose_fire(w.seat,w.req,w.id);once_note(s,w.seat,w.entry,w.req,w.id);}
    }
    for(unsigned s=0;s<2;++s) {   // one play: the clip is over, back to the riding stance (duel_manual_once: army the clip | side << 8 |
        PoseOnce &o=pose_once[s];   // state << 12, value the seat's slot timer, hex the clock)
        if(!o.on || pose_clock<o.at)continue;
        o.on=false;
        if(pointer(o.seat,0x138)!=o.entry) {   // another slot entry: only when it asked for no person clip of its own
            const unsigned asked=dword(o.seat,0x28);
            if((state==11 && !holding) || state>=12 || (asked<64u && asked!=static_cast<unsigned>(o.id)))continue;
        }
        pose_fire(o.seat,o.req,s?sc::kPoseStance1:sc::kPoseStance0);
#ifndef NO_RUNTIME_LOG
        if(pose_logs<kPoseLogs) {
            ++pose_logs;
            log_event("duel_manual_once",(static_cast<unsigned>(o.id)&255u)|(s<<8)|((state&255u)<<12),static_cast<unsigned>(dm::flt(o.seat,0x128)),static_cast<unsigned>(pose_clock));
        }
#endif
    }
    if(!planned)return;
    const float keep=sc::pose_timer(pose_plan,pose_elapsed,timer);
    if(keep!=timer){timer=keep;++pose_waits;}
    pose_last=timer;
}
static void frame_raw(Obj m) {
    if(seen_serial!=dm::scene_serial) {   // a new scene entered through 376020
        seen_serial=dm::scene_serial;
        if(scene)release_window(2);
        reset();
    }
    if(!dword(m,0x588)) {
        if(scene) {
            // duel_manual_scene: army holds | clicks << 8 | auto releases << 16 | bailed << 24 | original << 25 | 자동 used << 26 |
            // final pair applied << 27 | applied twice << 28, value swaps | joins << 8 | records << 16 | poll clicks << 24, hex +0xF1 final
            // pair row 0 | row 1 << 8 | engine rounds << 16 | winner << 24. duel_manual_scene2: army 무쌍 replays | (0: no 기합 pose since local311) << 8 | turnbacks
            // << 16 | 합 played straight on under 자동 << 24 (local308), value captions built | join misses << 16, hex gap holds | full
            // holds << 12 (a gap turned full counts in both) | join holds << 20 (local305).
            log_event("duel_manual_scene",(holds&0xFF)|((clicks&0xFF)<<8)|((autos&0xFF)<<16)|(bailed?1u<<24:0u)|(auto_original?1u<<25:0u)|
                          (auto_used?1u<<26:0u)|(applied?1u<<27:0u)|(applied_twice?1u<<28:0u),
                      (swaps&0xFF)|((joins&0xFF)<<8)|((records&0xFF)<<16)|((polls&0xFF)<<24),
                      (fin_person[0]?static_cast<unsigned char>(fin_person[0][0xF1]):0xFFu)|((fin_person[1]?static_cast<unsigned char>(fin_person[1][0xF1]):0xFFu)<<8)|
                          ((static_cast<unsigned>(duel.round)&0xFF)<<16)|((static_cast<unsigned>(duel.winner)&0xFF)<<24));
            log_event("duel_manual_scene2",(combos&0xFF)|((snaps&0xFF)<<16)|((auto_flows&0xFF)<<24),(cap_builds&0xFFFF)|(join_misses<<16),
                      (gap_holds&0xFFF)|((full_holds&0xFF)<<12)|((join_holds&0xFF)<<20));
            release_window(2);
            number_forget();   // the gauge goes with the scene
            scene=nullptr;on=false;holding=flow_on=false;
        }
        decided=true;return;
    }
    if(!decided) {decide(m);return;}
    if(!scene || m!=scene)return;
    const unsigned state=dword(m,0x4A0),round=dword(m,0x4A8);
    if(state!=last_state) {
        last_state=state;
        if(state_logs<kStateLogs) {
            ++state_logs;
            log_event("duel_manual_state",(state&0xFF)|((round&0xF)<<8)|(holding?1u<<12:0u)|((static_cast<unsigned>(hold_kind)&7)<<13)|((static_cast<unsigned>(duel.round)&0xFF)<<16),
                      hold_frames,blocks);
        }
    }
    if(on && !bailed && !start_hp_shown && state<0xB && entry_ok && seat(m,0) && seat(m,1)) {
        // local624 (user 「바로 체력이 저만큼 달아버려」): 37CBD0 makes both seats with 100 HP and the first 합 drops them to their real HP;
        // the relay shows its start HP from the first frame
        start_hp_shown=true;
        for(unsigned s=0;s<2;++s)dm::put32(seat(m,s),0x3C,static_cast<unsigned>(sc::start_hp(orig[sc::row_base(static_cast<int>(row_of_side[s]))+2])));
        gauge_refresh(m);
        log_event("duel_manual_start_hp",state,dword(seat(m,0),0x3C),dword(seat(m,1),0x3C));
    }
    if(state>=0x11) {duel_digits::clear_cells();end_sync(m);number_step(m,state,round);if(!bailed)caption_step(m);return;}
    number_step(m,state,round);   // also gives the digits back after a bail / the original scene
    if(bailed || !on)return;
    caption_step(m);
    pose_step(m,state,round);
    if(holding) {hold_step(m,state,round);return;}
    if(hold_due && state==0xB && round==1) {hold_begin(m);return;}
    if(flow_on)flow_step(m);
}
static void fault(Obj m) {
    __try {log_event("duel_manual_exception",1,blocks,dword(m,0x4A0));bail(m,9);}
    __except(EXCEPTION_EXECUTE_HANDLER) {bailed=true;on=false;holding=hold_due=final_ready=flow_on=false;force_block=nullptr;owner_released();}
}
static void frame(Obj m) {
    if(!mod_features.duel_relay || !m)return;
    __try {frame_raw(m);}
    __except(EXCEPTION_EXECUTE_HANDLER) {fault(m);}
}
// A relay scene (also after 「자동」 put the original block back): duel_multi picks its extras within 2 hexes; no other scene runs it.
static bool scene_on(Obj m) {return mod_features.duel_relay && scene && m==scene && !bailed;}
static void entry(Obj m) {
    if(!mod_features.duel_relay || !m)return;
    __try {
        memcpy(orig,m+0x60,sizeof orig);
        for(unsigned r=0;r<2;++r){arg_person[r]=pointer(m,0x20+r*8);saved_f1[r]=arg_person[r]?static_cast<unsigned char>(arg_person[r][0xF1]):0;}
        entry_ok=true;entry_serial=dm::scene_serial;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {entry_ok=false;log_event("duel_manual_exception",3,0,0);}
}
// The next 회심 hit of a 무쌍 round r: the receiver's HP before / after round r and the striker's damage take the next step, both seats'
// row copies and the receiver's seat HP follow, then state 0xD plays round r again (the round counter stays: 37D1C0 is not called).
// duel_manual_combo: army side hit | round << 4 | hit << 8 | hits << 12 | block << 16, value HP from | to << 8 | engine HP << 16, hex
// page 4 shown.
static void combo_next(Obj m,int r) {
    Combo &c=combo[r-1];
    const unsigned o=static_cast<unsigned>(c.side),s=o^1u;
    int *ro=row_of(blk,o),*rs=row_of(blk,s);
    const int from=c.seq[c.i],to=c.seq[c.i+1];
    ro[4+r-1]=from;ro[4+r]=to;rs[0xA+r]=from-to;
    ++c.i;
    memcpy(m+0x60,blk,0xC0);
    for(unsigned x=0;x<2;++x)memcpy(seat(m,x)+0x48,row_of(blk,x),0x58);
    dm::put32(seat(m,o),0x3C,static_cast<unsigned>(from));
    const bool shown4=page4(m);
    set_state(m,0xD);
    ++combos;
    log_event("duel_manual_combo",o|(static_cast<unsigned>(r)<<4)|(static_cast<unsigned>(c.i)<<8)|(static_cast<unsigned>(c.n)<<12)|((blocks&0xF)<<16),
              (static_cast<unsigned>(from)&0xFF)|((static_cast<unsigned>(to)&0xFF)<<8)|((static_cast<unsigned>(c.seq[c.n])&0xFF)<<16),shown4?1u:0u);
}
// Round r of the block on stage ended (+0x4A8 = r): the next hit of a 무쌍, the next round's fighters, or the end of the block.
static bool round_end_raw(Obj m) {
    const int r=static_cast<int>(dword(m,0x4A8));
    if(r>=1 && r<=block_n && combo[r-1].n>=2 && combo[r-1].i<combo[r-1].n) {combo_next(m,r);return true;}
    if(r>=1 && r<block_n) {show_round(m,r+1);return false;}   // the original round end goes on to round r + 1
    if(r!=block_n)return false;
    t_round_end=GetTickCount64();   // local305 duel_manual_flow: the 합's play time, the setup to the next hold
    for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i)disp_hp[s][i]=rounds[block_n-1].hp[s][i];
    if(block_n>=1 && rounds[block_n-1].r.extended)extend_note();   // local312
    if(final_ready) {
        end_caption(m);
        if(r<kBlockRounds && dword(seat(m,0),0x3C) && dword(seat(m,1),0x3C)) {set_state(m,0x11);return true;}   // ended without a KO (50 hits)
        return false;   // KO or round 5: the original end
    }
    {
        const int hp[2]={clamp_hp(s11::current(duel,0).hp),clamp_hp(s11::current(duel,1).hp)};
        neutral(blk,hp);put_block(m,blk,false);hold_due=true;
    }
    pages(m);
    set_state(m,9);   // the original round-1 setup, then state 0xB: the next hold (or the block the computer just played)
    return true;
}
static bool round_end(Obj m) {
    if(!mod_features.duel_relay || !on || bailed || !scene || m!=scene || !engine_on || !block_n)return false;
    __try {return round_end_raw(m);}
    __except(EXCEPTION_EXECUTE_HANDLER) {fault(m);return false;}
}
static bool force_damage(int *block) {
    if(!force_block || block!=force_block || GetCurrentThreadId()!=force_thread)return false;
    sc::force_targets(block,force_target);++force_hits;
    if(force_raise)
        for(int row=0;row<2;++row)if(block[sc::row_base(row)+4]<force_target[row])block[sc::row_base(row)+4]=force_target[row];
    return true;
}
static bool force_onehit() {
    if(!force_block || GetCurrentThreadId()!=force_thread)return false;
    ++onehit_skips;return true;
}
static void note_effects(int *) {}
// ---- results (local308) ----
// User (local307 play) 「승자 패자는 팀으로 적용되는데 사기증가/ 사기저하가 한명한테만 적용되서 그래. 그건 공통으로 가져가야지」 and 「싸운무장 모두
// 받는데 … 체력 패자 체력 60이하 승자체력 30이하로 바꾸자」: before 37AA90 gives the final pair the original result, every other member
// who fought (engine state 1, settle()'s bench rows: +0xF1 = the engine HP) takes its side's original per-person effect against the
// final fighter across —
//   winners: 37B170(member, final loser) (injury at HP <= 141A4C3F4 = 30, 2E9820, record, its unit's morale +141A4C3FC = 40) and
//            2BBED0(member, 0, final loser) (merit, 무력 exp);
//   losers:  37AD40(final winner, member, fate 0, kNoReport) (its unit's morale loss by the original formula, record, injury) and
//            2BBED0(member, 1, final winner); 37AD40's fourth argument only orders the 37B420 report pair (0 / 1), any other value
//            leaves the report out (one report a duel: the final pair's);
//   a draw:  37AB70 takes both of a pair, so per member: injury at HP <= 141A4C400 (27F250(member, 3, opponent, 0) as every duel
//            injury site calls it: r9 0), 2E9820, its unit's morale + 141A4C408, 2BBED0(member, 2, opponent).
// Members first: a capture or death of the final loser takes its unit, and 37B170 / 2BBED0 return early on an invalid opponent. A
// member whose unit already took a result (shared or missing unit) takes merit only. Capture and death stay the final loser's.
// The loser injury (37AD40, HP < 141A4C3DC = 75, call 37B016) during these calls and the final pair's: only HP <= kLoseInjury
// (duel_multi injury_hook; without the hook the original 75).
static const unsigned kWinFx=GA(GA_37B170),kLoseFx=GA(GA_37AD40),kMerit=GA(GA_2BBED0),kInjure=GA(GA_27F250),kRecover=GA(GA_2E9820),
                      kMoraleAdd=GA(GA_225240),kDrawInjury=GA(GA_1A4C400),kDrawMorale=GA(GA_1A4C408);
static const int kLoseInjury=60,kNoReport=2;
static DWORD fx_thread;
static bool fx_on;
static unsigned fx_rolls,fx_skips;   // loser injury calls let through / left out (HP above kLoseInjury) in this apply
static bool injury_skip(Obj person) {
    if(!fx_on || !person || GetCurrentThreadId()!=fx_thread)return false;
    const bool skip=static_cast<int>(static_cast<unsigned char>(person[0xF1]))>kLoseInjury;
    ++(skip?fx_skips:fx_rolls);
    return skip;
}
static Obj unit_of(Obj p) {return p?fn<Obj(__fastcall *)(Obj,int)>(GA(GA_22BAB0))(p,1):nullptr;}
struct FxSnap {unsigned hp,grade,morale;};
static FxSnap fx_snap(Obj p,Obj unit) {
    FxSnap s{static_cast<unsigned char>(p[0xF1]),static_cast<unsigned char>(p[0x161]),0xFFu};
    if(valid(unit))s.morale=static_cast<unsigned char>(unit[0x1A]);
    return s;
}
// duel_manual_team (per person): army side | slot << 4 | kind << 8 (0 win, 1 lose, 2 draw) | final pair << 11 | injury grade rose << 12
// | fault << 13 | unit shared or missing << 14, value id | opponent id << 16, hex +0xF1 before | grade before << 8 | grade after << 12 |
// unit +0x1A (morale) before << 16 | after << 24 (0xFF no unit). The final pair's rows come after 37AA90 (its loser's unit may be gone).
static void fx_log(unsigned s,unsigned slot,unsigned kind,bool final_pair,bool fault,bool shared,Obj p,Obj opp,const FxSnap &a,const FxSnap &b) {
    log_event("duel_manual_team",(s&1)|((slot&0xF)<<4)|((kind&7)<<8)|(final_pair?1u<<11:0u)|(b.grade>a.grade?1u<<12:0u)|(fault?1u<<13:0u)|
                  (shared?1u<<14:0u),
              dm::id_of(p)|(dm::id_of(opp)<<16),
              (a.hp&0xFF)|((a.grade&0xF)<<8)|((b.grade&0xF)<<12)|((a.morale&0xFF)<<16)|((b.morale&0xFF)<<24));
}
static void draw_one(Obj p,Obj opp,Obj unit) {
    const int cap=static_cast<int>(dword(image,kDrawInjury));
    if(static_cast<unsigned char>(p[0x161])<2 && static_cast<int>(static_cast<unsigned char>(p[0xF1]))<=cap)
        fn<void *(__fastcall *)(Obj,int,Obj,int)>(kInjure)(p,3,opp,0);
    fn<unsigned long long(__fastcall *)(Obj)>(kRecover)(p);
    if(valid(unit))fn<void(__fastcall *)(Obj,int)>(kMoraleAdd)(unit,static_cast<int>(dword(image,kDrawMorale)));
}
static void member_fx(unsigned kind,Obj p,Obj opp,Obj unit,bool shared) {
    if(!shared) {
        if(kind==0)fn<void(__fastcall *)(Obj,Obj)>(kWinFx)(p,opp);
        else if(kind==1)fn<void(__fastcall *)(Obj,Obj,int,int)>(kLoseFx)(opp,p,0,kNoReport);
        else draw_one(p,opp,unit);
    }
    fn<void(__fastcall *)(Obj,int,Obj)>(kMerit)(p,static_cast<int>(kind),opp);
}
// The members' effects. w = block[4] (row 0's W/L: 0 row 0 won, 1 row 1 won, 2 draw) must agree with the engine's winner side through
// row_of_side; otherwise (or an unresolved address) nothing is applied: duel_manual_team army 0x8000 | w, value engine winner, hex
// resolved. Returns the members applied.
static unsigned team_effects(const int *block) {
    const int w=block[4];
    const bool draw=w==2,won=duel.winner==0 || duel.winner==1;
    const bool match=draw?!won:(w==0 || w==1) && won && static_cast<int>(row_of_side[duel.winner])==w;
    const bool resolved=kWinFx && kLoseFx && kMerit && kInjure && kRecover && kMoraleAdd && kDrawInjury && kDrawMorale;
    if(!match || !resolved) {
        constexpr unsigned kTeamSkipped=32768;   // army bit 15: nothing applied
        log_event("duel_manual_team",kTeamSkipped|(static_cast<unsigned>(w)&0xFF),static_cast<unsigned>(duel.winner)&0xFF,resolved?1u:0u);
        return 0;
    }
    Obj units[2*kMembers]={};
    unsigned nu=0,done=0;
    for(unsigned r=0;r<2;++r){Obj u=unit_of(fin_person[r]);if(valid(u))units[nu++]=u;}
    for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i) {
        Obj p=member[s][i];
        if(!p || static_cast<int>(i)==duel.side[s].active || duel.side[s].f[i].state!=1)continue;
        const unsigned row=row_of_side[s];
        Obj opp=fin_person[row^1u];
        if(!opp)continue;
        const unsigned kind=draw?2u:static_cast<int>(row)==w?0u:1u;
        Obj u=unit_of(p);
        bool shared=!valid(u);
        for(unsigned k=0;k<nu && !shared;++k)if(units[k]==u)shared=true;
        if(!shared && nu<2*kMembers)units[nu++]=u;
        const FxSnap a=fx_snap(p,u);
        bool fault=false;
        __try {member_fx(kind,p,opp,u,shared);}
        __except(EXCEPTION_EXECUTE_HANDLER) {fault=true;}
        fx_log(s,i,kind,false,fault,shared,p,opp,a,fx_snap(p,u));
        ++done;
    }
    return done;
}
// local624: after the original results (injury, death and capture read the HP the duel ended on) everyone who fought keeps
// sc::after_hp in +0xF1. The final loser of a death or capture (block[3]) keeps the original's value. duel_manual_after (per person):
// army side | slot << 4, value id, hex +0xF1 before the duel | the original's after << 8 | ours << 16.
static void after_duel(const int *block) {
    const int w=block[4];
    for(unsigned s=0;s<2;++s)for(unsigned i=0;i<kMembers;++i) {
        Obj p=member[s][i];
        const bool last=static_cast<int>(i)==duel.side[s].active;
        if(!p || (!last && duel.side[s].f[i].state!=1))continue;
        if(last && block[3] && (w==0 || w==1) && static_cast<int>(row_of_side[s])!=w)continue;
        const int left=static_cast<unsigned char>(p[0xF1]),keep=sc::after_hp(member_f1[s][i],left);
        p[0xF1]=static_cast<unsigned char>(keep);
        log_event("duel_manual_after",s|(i<<4),dm::id_of(p),static_cast<unsigned>(member_f1[s][i])|(static_cast<unsigned>(left)<<8)|(static_cast<unsigned>(keep)<<16));
    }
}
// 378890 (state 0x15): the members' effects, then 37AA90 with the final pair; a second pass on the same block is left out.
// duel_manual_apply: army 1 applied | 2 second pass left out | fault << 4 | members' fault << 5 | members applied << 8 | loser injury
// rolls let through << 12 | left out << 16, value ids final row 0 << 16 | row 1, hex W/L row 0 | row 1 << 4 | fate << 8.
static bool apply(Obj,int *block) {
    if(!mod_features.duel_relay || !final_ready || bailed || !scene || block!=reinterpret_cast<int *>(scene+0x60))return false;
    if(applied) {applied_twice=true;log_event("duel_manual_apply",2,0,0);return true;}
    applied=true;
    fx_rolls=fx_skips=0;fx_thread=GetCurrentThreadId();fx_on=true;
    unsigned members=0;
    bool team_fault=false,fault=false;
    __try {members=team_effects(block);}
    __except(EXCEPTION_EXECUTE_HANDLER) {team_fault=true;}
    Obj fu[2]={};FxSnap fb[2]={};
    for(unsigned r=0;r<2;++r)if(fin_person[r]){fu[r]=unit_of(fin_person[r]);fb[r]=fx_snap(fin_person[r],fu[r]);}
    __try {fn<void(__fastcall *)(Obj,int *)>(dm::kApply)(reinterpret_cast<Obj>(fin_arg),block);}
    __except(EXCEPTION_EXECUTE_HANDLER) {fault=true;}
    fx_on=false;
    const int w=block[4];
    for(unsigned r=0;r<2;++r)
        if(fin_person[r])
            fx_log(side_of_row[r],static_cast<unsigned>(duel.side[side_of_row[r]].active),w==2?2u:static_cast<int>(r)==w?0u:1u,true,fault,false,
                   fin_person[r],fin_person[r^1u],fb[r],fx_snap(fin_person[r],fu[r]));
    log_event("duel_manual_apply",1|(fault?0x10u:0u)|(team_fault?0x20u:0u)|((members&0xF)<<8)|((fx_rolls&0xF)<<12)|((fx_skips&0xF)<<16),
              (dm::id_of(fin_person[0])<<16)|dm::id_of(fin_person[1]),
              (static_cast<unsigned>(block[4])&0xF)|((static_cast<unsigned>(block[0x1A])&0xF)<<4)|((static_cast<unsigned>(block[3])&0xFF)<<8));
    __try {after_duel(block);}
    __except(EXCEPTION_EXECUTE_HANDLER) {log_event("duel_manual_after",0x8000,0,0);}
    return true;
}
// The 378890 records (37BA10) of a settled relay scene name the final pair (an original duelist maps to the final fighter of its row);
// after a left-out second pass they are dropped. duel_manual_record: army kind | dropped << 4, value ids a << 16 | b, hex fate.
static bool record(Obj a,Obj b,unsigned kind,int fate) {
    if(!mod_features.duel_relay || !final_ready || bailed)return false;
    Obj x=a,y=b;
    for(unsigned r=0;r<2;++r){if(a==arg_person[r] && fin_person[r])x=fin_person[r];if(b==arg_person[r] && fin_person[r])y=fin_person[r];}
    ++records;
    log_event("duel_manual_record",(kind&0xF)|(applied_twice?0x10u:0u),(dm::id_of(x)<<16)|dm::id_of(y),static_cast<unsigned>(fate));
    if(!applied_twice)fn<void(__fastcall *)(Obj,Obj,unsigned,int)>(dm::kRecord)(x,y,kind,fate);
    return true;
}
// duel_multi riders (local622): the seat side that won a settled relay duel (-1: not over, a draw, not a relay scene); its waiting
// riders close in beside it in the end scene (sc::end_spot).
static int end_winner() {
    if(!mod_features.duel_relay || !scene || bailed || !final_ready || !duel.finished)return -1;
    return duel.winner==0 || duel.winner==1?duel.winner:-1;
}
// duel_multi riders: an extra of a relay scene stays under the ground until the engine brought it in (before the engine starts:
// every pick of the scene).
static bool rider_hidden(Obj person) {
    if(!mod_features.duel_relay || !scene || !person)return false;
    if(!engine_on) {
        for(unsigned r=0;r<2;++r)for(unsigned s=0;s<2;++s)if(dm::picked[r][s]==person)return true;
        return false;
    }
    for(unsigned s=0;s<2;++s)for(unsigned i=1;i<kMembers;++i)if(member[s][i]==person)return !shown[s][i];
    return false;
}
// duel_multi waiting bars of a relay scene (local295, user 「장비,유비,관우 순으로 일기토 참여함 그런데 왜 UI가 2명까지밖에 안보이지?」): per
// side every waiting member (came in, not seated, HP left) as the stage shows it, most HP in row 0, the next in row 1; nobody = that
// cell hidden (809110 still needs a person in it).
static bool bar_want(Obj who[2][2],int hp[2][2],bool show[2][2]) {
    if(!mod_features.duel_relay || !scene || bailed || dm::scene_manager!=scene)return false;
    for(unsigned s=0;s<2;++s) {
        int top[2]={-1,-1};
        if(engine_on)
            for(int i=0;i<kMembers;++i) {
                if(i==seated[s] || !member[s][i] || !shown[s][i] || disp_hp[s][i]<=0)continue;
                if(top[0]<0 || disp_hp[s][i]>disp_hp[s][top[0]]){top[1]=top[0];top[0]=i;}
                else if(top[1]<0 || disp_hp[s][i]>disp_hp[s][top[1]])top[1]=i;
            }
        for(unsigned r=0;r<2;++r) {
            if(top[r]>=0) {who[r][s]=member[s][top[r]];hp[r][s]=disp_hp[s][top[r]];show[r][s]=true;}
            else {who[r][s]=pointer(seat(scene,s),0xB0);hp[r][s]=0;show[r][s]=false;}
        }
    }
    return true;
}
static bool hold_dir(Obj m,float f[2]) {
    if(!mod_features.duel_relay || !holding || !scene || m!=scene)return false;
    dir_of(ph,f[0],f[1]);return true;
}
static unsigned snap_serial() {return snaps;}
static bool holding_now(Obj m) {return mod_features.duel_relay && holding && scene && m==scene;}
static void scene_close(Obj) {   // the day's close (44AEAF, before the original 37D040)
    if(!mod_features.duel_relay)return;
    __try {release_window(2);number_forget();scene=nullptr;on=false;holding=flow_on=false;}
    __except(EXCEPTION_EXECUTE_HANDLER) {owner_released();}
}
}
