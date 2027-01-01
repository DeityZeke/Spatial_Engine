// One Windows process can visit many views. Releasing the presentation does
// not destroy a private world during a local comparison. Remote sessions
// never pause or enter local reference scenes from this browser.
struct Application {
    ui::FrontEnd front;
    ui::Choice next;
    bool interactive{};
    std::unique_ptr<shared::SharedPlay> privateWorld;

    void progress(const char *step) {
        if(interactive)front.progress(step);
    }
    static void checkSession(const Game &g) {
        if(!g.session)return;
        auto &client=g.session->client;
        if(client.channel()->closed) {
            auto why=client.channel()->error();
            if(why.empty())why="The connection closed.";
            throw std::runtime_error(why);
        }
    }
    void waitForWorld(Game &g,bool resume) {
        auto limit=GetTickCount64()+30000;
        while(!g.session->client.frame) {
            if(resume && g.session->client.channel()->closed)
                throw std::runtime_error("Could not load your Riverlands save. "+g.session->client.channel()->error());
            checkSession(g);
            if(GetTickCount64()>limit)throw std::runtime_error("Timed out waiting for the first world update.");
            g.session->tick(g);
            if(interactive)front.checkCancel();
            if(!g.session->client.frame)MsgWaitForMultipleObjects(0,nullptr,FALSE,10,QS_ALLINPUT);
        }
    }
    void apply(Game &g,FramePacer &limiter) {
        auto &p=front.prefs;
        limiter.budget={p.rates[p.rate]};
        g.profile.cap=limiter.label();
        g.mouseScale=.001*(2+p.sensitivity);
        if(g.profile.active!=p.profile)g.profile.toggle();
        g.show=p.hud;
    }
    bool panel(Game &g,Display &display,FramePacer &limiter,bool embedded) {
        auto browser=g.menuRequest==Game::MenuRequest::laboratory;
        g.menuRequest=Game::MenuRequest::closed;
        interactive=true;
        // Release input before yielding focus. Continue consuming authoritative
        // frames during the menu so a connected guest stays synchronized.
        std::fill_n(g.keys,256,false);
        g.sliding=g.dragging=false;
        ReleaseCapture();
        std::optional<std::pair<shared::Id,shared::Id>> paused;
        bool checkedPause=false;
        auto service=[&] {
            checkSession(g);
            if(g.session)g.session->tick(g);
            if(embedded && g.terrain->paused && !checkedPause && std::getenv("ASLW_UI_TRACE")) {
                auto &f=*g.session->client.frame;
                if(!paused)paused={{f.tick,f.physical}};
                else if(f.tick>=paused->first+3) {
                    checkedPause=true;
                    ui::trace(paused->second==f.physical?"Private pause held":"Private pause advanced");
                }
            }
        };
        service();
        bool pausedByMenu=embedded && !g.terrain->paused;
        auto command=[&](shared::Action action) {
            if(!g.session->client.act(action,*g.terrain,g.player))
                throw std::runtime_error("The server command queue is full.");
        };
        if(pausedByMenu)command(shared::Action::suspend);
        front.prefs.profile=g.profile.active;
        front.prefs.hud=g.show;
        EnableWindow(display.win,FALSE);
        next=front.pause(browser,embedded,g.session && g.session->client.frame->admin,
                         !g.session,!!privateWorld,service);
        using enum ui::Event;
        if(next.event==menu || next.event==quit)return false;
        if(pausedByMenu)command(shared::Action::resume);
        if(next.event==compare || next.event==returnToWorld) {
            if(embedded)privateWorld=std::move(g.session);
            return false;
        }
        if(next.event==travel)g.session->key(g,next.id);
        if(next.event==visit)g.session->visit(next.id,g);
        if(next.event==save)command(shared::Action::save);
        apply(g,limiter);
        EnableWindow(display.win,TRUE);
        front.hide();
        SetForegroundWindow(display.win);
        return true;
    }
};
