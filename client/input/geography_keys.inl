// Part of the desktop host. Recipes are independent specimens.
// Reloading a slot replaces the selected specimen including its edits.
void geographyKey(int k) {
    using Recipe=Geography::Recipe;
    using Mode=Geography::Mode;
    auto &lab=*geography;
    auto spec=lab.recipe();
    auto message=[&](const char *what) {notice=what;until=GetTickCount64()+1650;};
    until=0;
    if(k==VK_F12)capture=true;
    else if(k=='H')show=!show;
    else if(k=='C') {
        lab.section=!lab.section;
        if(!lab.section)lab.ensureClear(player);
    }
    else if(k=='Z' && lab.section)lab.zoom=!lab.zoom;
    else if(k=='F' && !spec.inspector()) {
        // Select the diagonal control, then reflect it without moving
        // the camera relative to the formation.
        bool comparing=spec.family==Recipe::fin && !spec.shift && !spec.seed &&
                       (spec.angle==3 || spec.angle==7);
        lab.select({Recipe::fin,comparing?spec.mode:Mode::coarse,0,
                    comparing && spec.angle==7?3u:7u,0,spec.tilt});
        lab.slice=0;lab.diagnostic=0;
        lab.visit(player,1);
    }
    else if(k=='B')lab.diagnostic=(lab.diagnostic+1)%6;
    else if(k=='I')lab.inventory=!lab.inventory;
    else if(k=='V')lab.visit(player,(lab.view+1)%Geography::views);
    else if(k==VK_END && spec.family>=Recipe::mesa)lab.visit(player,Geography::detail);
    else if(k=='J')lab.visit(player,3);
    else if(k==VK_HOME)lab.visit(player,0);
    else if(k=='X' || k=='R') {
        if(lab.section)return message("C    Return to the 3D view first");
        auto start=Profiler::Clock::now();
        if(k=='X') {
            if(lab.cut(player))message(lab.lastMask()==3?"Shared cut    A and B":"Local cut    Rock moved to stock");
            else message("Aim at an interior station above the base");
        } else message(lab.undo(player)?"Last cut restored":"No cut or observer in the way");
        profile.pending.edit+=Profiler::elapsed(start);
    } else if(k==VK_F5 || k==VK_F9) {
        try {
            auto slot=terrainDir()/(style==Style::grid?"formation-grid.bin":"formation-mesh.bin");
            if(k==VK_F5) {
                std::filesystem::create_directories(slot.parent_path());
                save::publish(slot,lab.checkpoint());
                message("Saved this specimen");
            } else {
                lab.load(save::read(slot));lab.slice=0;lab.visit(player,0);
                message("Specimen and edits restored");
            }
        } catch(const std::exception &e) {
            std::cerr<<e.what()<<std::endl;
            message("Slot unavailable or incompatible");
        }
    } else {
        bool ridge=spec.family==Recipe::fin;
        if(k>='1' && k<='5') {
            spec=Recipe{};
            spec.family=Recipe::Family(k-'1');
            if(spec.family!=Recipe::fin) {
                spec.angle=spec.shift=0;
                spec.mode=Mode::refined;
                if(spec.family>=Recipe::mesa)spec.mode=Mode::compound;
                else spec.tilt=0;
            }
        } else if(k>='6' && k<='8') {
            spec={Recipe::Family(k-'1'),Mode::refined,0,0,0,0};
            if(k=='8')spec.shape.curve=2;
        } else if(k=='T')spec.tilt=(spec.tilt+1)%4;
        else if(spec.inspector()) {
            auto &s=spec.shape;
            if(k==VK_TAB)s.curve=(s.curve+1)%3;
            else if(k=='F')s.diagonal^=1;
            else if(k=='N')s.bands=s.bands==8?2:s.bands*2;
            else if(k=='O')s.scale=(s.scale+1)%3;
            else if(k==VK_OEM_COMMA || k==VK_OEM_PERIOD) {
                if(spec.family==Recipe::terraces)return message("6 or 7    Change corners on a sample");
                s.mask=(s.mask+(k==VK_OEM_COMMA?15:1))%16;
            } else return;
        } else if(k=='N')spec.seed=(spec.seed+1)%3;
        else if(k==VK_TAB && spec.family>=Recipe::mesa)
            spec.mode=spec.mode==Mode::compound?Mode::refined:
                      spec.mode==Mode::refined?Mode::coarse:Mode::compound;
        else if(k==VK_TAB)spec.mode=Mode((unsigned(spec.mode)+1)%(ridge?3:2));
        else if(ridge && (k==VK_OEM_COMMA || k==VK_OEM_PERIOD))
            spec.angle=(spec.angle+(k==VK_OEM_COMMA?7:1))%8;
        else if(ridge && k=='O')spec.shift=(spec.shift+1)%4;
        else return;
        auto old=lab.recipe();
        lab.select(spec);
        if(k>='1' && k<='8') {lab.slice=0.;lab.diagnostic=0;lab.visit(player,0);}
        else if(old.shape.scale!=spec.shape.scale) {
            double ratio=spec.shape.side()/old.shape.side();
            lab.slice=std::clamp(lab.slice*ratio,-16.,16.);
            auto eye=player.eye*ratio;
            if(eye.y>60 || eye.y< -6 || std::abs(eye.x)>65 || std::abs(eye.z)>65) {
                bool section=lab.section;
                lab.visit(player,lab.view);lab.section=section;
            } else {
                player.eye=eye;
                if(!lab.section)lab.ensureClear(player);
            }
        } else if(!lab.section && (old.angle!=spec.angle || old.seed!=spec.seed))
            lab.visit(player,lab.view);
        else if(!lab.section)lab.ensureClear(player);
    }
}
