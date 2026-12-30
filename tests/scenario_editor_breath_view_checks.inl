// breath1229: 「숨쉬기」 of 「얼굴 맞추기」 (scenario_editor_breath_view.inl): the curves by the mouse, what is written into the scenario, 되돌리기, a face whose curve alone is changed, and a PC where another mod holds the place.
static void breath_view_checks(const std::wstring &dir,ULONGLONG &t) {
    const auto redraw=[&] {++rev;settle(t+=10000);};const auto &f=photo::now;const sedit::World w=game_world();constexpr unsigned who=27;uint8_t *p=sedit::person_num(w,who);const unsigned was=face_of(p);const size_t steps=edit::undo.size(),ops=edit::current.ops.size();
    photo::harness_game.clear();breathing::harness_free=true;breathing::asked=false;set_tab(TabBase);m.people_all=true;m.person=who;m.page=5;m.id_page=0;m.face_pick=false;picture_reset();redraw();click(HAct,ActFaceGrid,t+=10000);
    copy_picture(test_person(false));{unsigned a=0;if(!paste_spot(a)) {miss("breath: Ctrl+V has a place here");return;}push(EvPress,HAct,ActPicPaste,0,false,a);settle(t+=10000);}
    if(m.pic!=photo::Fit || f.airing || f.shape.still)miss("a new picture breathes unless he says no",m.pic);
    const auto cells=[&](unsigned face) {unsigned n=0;for(const sedit::Op &o:edit::current.ops)n+=o.kind==sedit::OpKind::FaceBreath && o.a==face;return n;};
    const auto says=[&](unsigned face) {breath::Curve c;return breathing::curve_of(face,c)?c.on?1:0:-1;};const auto kept=[&](unsigned face) {breath::Curve c;breathing::curve_of(face,c);return c;};
    click(HAct,ActPicBreath,t+=10000);if(!f.airing || !f.middle || !photo::air.face.w || !photo::air.flat.w) {miss("숨쉬기 opens and both pictures are there",f.airing);return;}
    if(surfaces[SurfFitRow0+1].rev || surfaces[SurfFitRow0+2].rev || !surfaces[SurfFitBig].rev)miss("the windows of the other page are gone");
    shot(dir,L"144_breath");
    {const unsigned r=photo::air.face_rev;settle(t+=700);if(photo::air.face_rev==r)miss("the face moves by itself",r);}
    const auto on=[&](double x,double y) {return POINT{static_cast<LONG>((photo::view_x+photo::BoxX+x*photo::AirK)*gfx::s+.5),static_cast<LONG>((photo::view_y+photo::BoxY+y*photo::AirK)*gfx::s+.5)};};
    const auto curve=[&] {return photo::curve_now(f.shape);};
    const auto drag=[&](POINT at,int dy) {mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at);settle(t+=5000);at.y+=dy;mouse(WM_MOUSEMOVE,at);settle(t+=100);mouse(WM_LBUTTONUP,at);settle(t+=5000);if(m.slide)miss("breath: let go",m.slide);};
    const auto twice=[&](POINT at) {for(int i=0;i<2;++i) {mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at);slide_follow();edit_frame(t+=40);mouse(WM_LBUTTONUP,at);edit_frame(t+=40);}settle(t+=5000);};
    const breath::Curve first=curve();const double per=1/(photo::AirK*gfx::s);
    {   // a point bends the line, the line between two goes as a whole, each press is one step
        const breath::Point q=first.line[0][1];drag(on(breath::shown_x(q),q.y),30);const breath::Curve c=curve();if(std::abs(c.line[0][1].y-q.y-30*per)>3*per+1 || c.line[0][0]!=first.line[0][0] || c.line[1]!=first.line[1])miss("a point goes with the hand",c.line[0][1].y);
        const breath::Bounds b=breath::bounds(c);drag(on(150,b.y[0][150]),-25);const breath::Curve d=curve();if(d.line[0][0].y>=c.line[0][0].y || d.line[0][1].y>=c.line[0][1].y || d.line[0][2].y>=c.line[0][2].y)miss("the line goes as a whole",d.line[0][0].y);
        if(f.steps.size()!=2)miss("breath: a drag is one step",static_cast<long long>(f.steps.size()));
        push(EvKey,'Z');settle(t+=100);if(curve()!=c)miss("breath: Ctrl+Z");
        drag(on(300,60),40);if(curve()!=c || f.steps.size()!=1)miss("beside the lines nothing is taken",static_cast<long long>(f.steps.size()));
    }
    {   // two presses: a point more, a point less
        const size_t n=curve().line[0].size();const breath::Bounds b=breath::bounds(curve());twice(on(150,b.y[0][150]));if(curve().line[0].size()!=n+1)miss("two presses on the line: a point more",static_cast<long long>(curve().line[0].size()));
        const breath::Curve c=curve();if(c.line[0].size()==n+1) {const breath::Point q=c.line[0][1];twice(on(q.x,q.y));if(curve().line[0].size()!=n)miss("two presses on a point: gone",static_cast<long long>(curve().line[0].size()));}
        twice(on(breath::shown_x(curve().line[0][0]),curve().line[0][0].y));if(curve().line[0].size()!=n)miss("an end stays",static_cast<long long>(curve().line[0].size()));
    }
    click(HAct,ActPicBreathTint,t+=100);if(!f.tinted)miss("조각 색 보기");shot(dir,L"145_breath_tint");click(HAct,ActPicBreathTint,t+=100);
    click(HAct,ActPicBreathOff,t+=100);if(!f.shape.still)miss("멈춤");settle(t+=2000);{const unsigned r=photo::air.face_rev;settle(t+=2000);if(photo::air.face_rev!=r)miss("a still face is drawn once",photo::air.face_rev-r);}click(HAct,ActPicBreathOn,t+=100);if(f.shape.still)miss("숨쉼");
    {   // breath1229-8: 「숨쉬기 없음」 has no curves in sight or in reach; 「숨쉬기 켬」 brings them back as they were
        const breath::Curve c=curve();click(HAct,ActPicBreathOff,t+=100);settle(t+=2000);shot(dir,L"146_breath_none");const size_t n=f.steps.size();
        drag(on(breath::shown_x(c.line[0][1]),c.line[0][1].y),30);if(f.steps.size()!=n || !f.shape.still)miss("without breathing: no curve to take",static_cast<long long>(f.steps.size()));
        click(HAct,ActPicBreathOn,t+=100);settle(t+=2000);if(curve()!=c)miss("the curves are back");
    }
    people_escape();redraw();if(f.airing || m.pic!=photo::Fit || !surfaces[SurfFitRow0+1].rev)miss("Esc: back to the nine windows",m.pic);
    click(HAct,ActPicBreath,t+=10000);const breath::Curve mine=curve();click(HAct,ActPicDone,t+=10000);const unsigned one=face_of(p);
    if(one==was || m.pic || cells(one)!=1+mine.line[0].size()+mine.line[1].size() || says(one)!=1 || kept(one)!=mine)miss("이 얼굴로 하기: the scenario has the curve",cells(one));
    if(photo::air.face.w || photo::air.have.of)miss("nothing of the page stays");
    undo_last();settle(t+=100);if(face_of(p)!=was || edit::undo.size()!=steps || edit::current.ops.size()!=ops || says(one)!=-1)miss("one 되돌리기 takes both back",static_cast<long long>(edit::undo.size()));
    // ---- a face he has already: only its curve
    live_person_field(who,sedit::FieldFace,one,true);redraw();click(HAct,ActPicAgain0,t+=10000);if(m.pic!=photo::Fit || !f.again || f.had || !f.shape.still)miss("a face the scenario says nothing of stands still",m.pic);
    click(HAct,ActPicDone,t+=10000);if(face_of(p)!=one || cells(one) || m.pic)miss("and nothing is written of it",cells(one));
    click(HAct,ActPicAgain0,t+=10000);click(HAct,ActPicBreath,t+=10000);click(HAct,ActPicBreathOn,t+=100);const size_t before=edit::undo.size();click(HAct,ActPicDone,t+=10000);
    if(face_of(p)!=one || says(one)!=1 || edit::undo.size()!=before+1)miss("turned on: the same number, one step",face_of(p));
    const breath::Curve now_=kept(one);click(HAct,ActPicAgain0,t+=10000);if(!f.had || f.shape.still || curve()!=now_)miss("it opens as it was left");click(HAct,ActPicBreath,t+=10000);
    {const breath::Point q=curve().line[1][1];drag(on(breath::shown_x(q),q.y),-20);}click(HAct,ActPicBreathOff,t+=100);const breath::Curve last=curve();click(HAct,ActPicDone,t+=10000);if(says(one)!=0 || kept(one)!=last)miss("turned off: the curve is kept",says(one));
    undo_last();settle(t+=100);if(kept(one)!=now_)miss("되돌리기: the curve before");
    // ---- another mod holds the place
    breathing::harness_free=false;click(HAct,ActPicAgain0,t+=10000);click(HAct,ActPicBreath,t+=10000);click(HAct,ActPicBreathOff,t+=100);click(HAct,ActPicBreathOn,t+=100);if(!f.shape.still || session::message.find(L"연결하지 못했습니다")==std::wstring::npos)miss("he is told that it cannot breathe");
    breathing::harness_free=true;for(int i=0;i<3;++i) {people_escape();redraw();}
    while(edit::undo.size()>steps) {const size_t n=edit::undo.size();undo_last();if(edit::undo.size()>=n)break;}settle(t+=100);if(face_of(p)!=was || says(one)!=-1 || edit::current.ops.size()!=ops)miss("breath: all taken back",static_cast<long long>(edit::current.ops.size()));
    m.face_pick=false;m.person=-1;m.people_all=false;picture_reset();redraw();
}
