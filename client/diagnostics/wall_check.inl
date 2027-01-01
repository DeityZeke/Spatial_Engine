// Fixed time and full detail. Compare the same ground patch with the fire
// behind the camera, so no panel or emitter pixels can enter the measurement.
void checkWall(Game &g,Display &display,Vulkan &renderer) {
    auto require=[](bool ok,const char *reason) { if(!ok) throw std::runtime_error(reason); };
    g.show=false;
    g.trails=false;
    g.update(renderer);
    g.player={{-3.45,1.57,.4},-1.570796327,-1.38};
    auto capture=[&] {
        g.capture=true;
        display.draw(g,renderer);
        auto p=static_cast<uint32_t *>(display.data);
        std::vector<uint32_t> image(p,p+width*height);
        std::memset(p,0,width*height*4);
        g.capture=false;
        return image;
    };
    auto patch=[](const auto &image) {
        double red=0;
        for(int y=height/2-32;y<height/2+32;++y)
            for(int x=width/2-32;x<width/2+32;++x)
                red+=double((image[y*width+x]>>16)&255)/4096.;
        return red;
    };
    auto change=[&] {
        auto previous=g.profile.pending.upload;
        g.key(VK_SPACE);
        g.update(renderer);
        auto bytes=g.profile.pending.upload-previous;
        require(bytes && g.moduleWrites==sizeof(preview::Instance),"Expected one changed panel");
        return bytes;
    };
    auto dark=capture();
    auto bytes=change();
    auto bright=capture();
    g.key(VK_F11);
    require(capture()==bright,"Panel shadows disagree between Tiles and All");
    g.key(VK_F11);
    auto sky=capture();
    g.key(VK_F11);
    change();
    auto restored=capture();
    std::cout<<"Ground red closed/open/sky/restored "<<patch(dark)<<"/"<<patch(bright)<<"/"
             <<patch(sky)<<"/"<<patch(restored)<<", scene bytes "<<bytes<<", instance bytes "
             <<g.moduleWrites<<std::endl;
    require(dark==restored,"Reinstallation changed pixels");
    require(patch(bright)>patch(dark)+.5 && patch(bright)>patch(sky)+.5,"No off-camera spill");
    g.key(VK_F1);
    auto overview=capture();
    g.key(VK_OEM_6);
    auto remote=change();
    require(overview!=capture(),"Remote panel image stale");
    change();
    require(overview==capture(),"Remote restoration changed pixels");
    std::cout<<"Remote scene bytes "<<remote<<std::endl;
}
