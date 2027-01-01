#include "voxel_mesh.hpp"
#include "voxel_profiles.hpp"
#include "voxel_modular.hpp"
#include "voxel_components.hpp"
#include "authored_scene.hpp"
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <windowsx.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace {
using namespace voxel;
namespace fs=std::filesystem;
Path appDir;
std::string extension(const Path &path) {
    auto ext=path.extension().string();
    std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::tolower(c));});
    return ext;
}
#ifdef _WIN32
Path blender() {
    if(auto *s=_wgetenv(L"SPATIAL_BLENDER"))return s;
    if(auto *root=_wgetenv(L"LOCALAPPDATA")) {
        Path cached=Path(root)/L"SpatialEngine/tools/blender-5.1.2-windows-x64/blender.exe";
        if(fs::is_regular_file(cached))return cached;
    }
    if(auto *s=_wgetenv(L"ProgramFiles")) {
        Path root=Path(s)/"Blender Foundation",latest;
        if(fs::is_directory(root))
            for(auto &entry:fs::directory_iterator(root)) {
                auto exe=entry.path()/"blender.exe";
                if(fs::is_regular_file(exe) && exe>latest)latest=exe;
            }
        if(!latest.empty())return latest;
    }
    if(auto *path=_wgetenv(L"PATH")) {
        wchar_t found[32768];
        auto n=SearchPathW(path,L"blender.exe",nullptr,32768,found,nullptr);
        if(n && n<32768)return found;
    }
    throw std::runtime_error("Install Blender or set SPATIAL_BLENDER to blender.exe for this format. OBJ opens directly.");
}
#endif
void convert(const Path &input,const Path &output) {
    auto bridge=appDir/"voxel_blender.py";
    if(!fs::is_regular_file(bridge))throw std::runtime_error("Missing voxel_blender.py beside the executable");
    if(fs::file_size(input)>(512ull<<20))throw std::runtime_error("Blender source exceeds 512 MiB");
#ifdef _WIN32
    auto exe=blender();
    auto quote=[](const Path &p) {
        if(p.native().find(L'"')!=std::wstring::npos)throw std::invalid_argument("Invalid path");
        return L"\""+p.native()+L"\"";
    };
    auto line=quote(exe)+L" --background --factory-startup --disable-autoexec --offline-mode "
        L"--python-exit-code 1 --python "+quote(bridge)+L" -- "+quote(input)+L" "+quote(output);
    STARTUPINFOW info{};
    info.cb=sizeof(info);
    PROCESS_INFORMATION child{};
    if(!CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&info,&child))
        throw std::runtime_error("Cannot launch Blender. Check SPATIAL_BLENDER.");
    CloseHandle(child.hThread);
    WaitForSingleObject(child.hProcess,INFINITE);
    DWORD status=1;
    GetExitCodeProcess(child.hProcess,&status);
    CloseHandle(child.hProcess);
    bool success=status==0;
#else
    const char *exe=std::getenv("SPATIAL_BLENDER");
    if(!exe)exe="blender";
    auto child=fork();
    if(child==0) {
        execlp(exe,exe,"--background","--factory-startup","--disable-autoexec","--offline-mode",
               "--python-exit-code","1","--python",bridge.c_str(),"--",input.c_str(),output.c_str(),nullptr);
        _exit(127);
    }
    int status=0;
    bool success=child>0 && waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0;
#endif
    if(!success || !fs::is_regular_file(output))
        throw std::runtime_error("Blender conversion failed. Check Blender 5.1+, the active scene and mesh budget.");
}
Object load(const Path &source,Options cfg) {
    auto type=extension(source);
    if(type==".obj" || type==".mvx")return voxel::open(source,cfg);
    if(type!=".fbx" && type!=".blend" && type!=".glb" && type!=".gltf" && type!=".stl" && type!=".ply")
        throw std::invalid_argument("Select an OBJ, FBX, BLEND, GLB, GLTF, STL, PLY or previously exported MVX");
    Path temp=fs::temp_directory_path()/("spatial-voxel-"+std::to_string(std::random_device{}()));
    if(!fs::create_directory(temp))throw std::runtime_error("Cannot create conversion folder");
    struct Cleanup {
        Path folder;
        ~Cleanup() {
            std::error_code ec;
            fs::remove(folder/"mesh.obj",ec);
            fs::remove(folder,ec);
        }
    } cleanup{temp};
    auto obj=temp/"mesh.obj";
    convert(fs::absolute(source),obj);
    return voxel::open(obj,cfg);
}
#ifdef _WIN32
#include "voxel_editor.inl"
#endif
int run(const std::vector<Path> &args) {
    Path input,output;
    Options cfg;
    bool replace=false,view=false,check=false;
    for(std::size_t i=1;i<args.size();++i) {
        auto &arg=args[i];
        if(arg=="--solid")cfg.fill=true;
        else if(arg=="--z-up")cfg.zUp=true;
        else if(arg=="--replace")replace=true;
        else if(arg=="--view")view=true;
        else if(arg=="--check")check=true;
        else if(arg=="--cells" || arg=="--material") {
            if(++i==args.size())throw std::invalid_argument("Missing number");
            auto text=args[i].string();
            std::size_t used=0;
            auto n=std::stoul(text,&used);
            if(used!=text.size() || !n || n>maxSide)throw std::invalid_argument("Invalid option value");
            if(arg=="--cells")cfg.cells=unsigned(n);
            else cfg.material=unsigned(n);
        } else if(arg=="--help") {
            std::cout<<"voxel_object [source [result.mvx]] [--cells 4..192] [--solid] [--material 1..24]\n"
                       "             [--z-up] [--replace] [--view] [--check]\n"
                       "OBJ is native. FBX, BLEND, GLB, GLTF, STL and PLY use local Blender.\n"
                       "No output path opens the editable Windows preview. --check validates without saving.\n";
            return 0;
        } else if(arg.native().starts_with('-') || !output.empty())throw std::invalid_argument("Unexpected argument. Try --help");
        else if(input.empty())input=arg;
        else output=arg;
    }
    if(cfg.cells<4 || cfg.material>=colors.size())throw std::invalid_argument("Invalid grid size or palette index");
    if(input.empty() && (check || !output.empty()))throw std::invalid_argument("Missing source");
    if(!input.empty() && !output.empty() && fs::exists(output) && fs::equivalent(input,output))
        throw std::invalid_argument("Choose a separate output path");
    Object object;
    if(!input.empty()) {
        object=load(input,cfg);
        auto inspection=object.inspection();
        std::cout<<"MVX1  "<<inspection.cells[0]<<" occupied cells, "<<inspection.chunks[0]<<" chunks at "<<object.scale<<" cells/m\n";
        if(!output.empty() && !check)save(object,output,replace);
    }
    if(view || (!check && output.empty())) {
#ifdef _WIN32
        return editor(std::move(object),input,cfg);
#else
        throw std::invalid_argument("Use an output path or --check. Interactive preview requires Windows.");
#endif
    }
    return 0;
}
}
int main(int argc,char **argv) try {
    std::vector<Path> args;
#ifdef _WIN32
    (void)argv;
    auto raw=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(!raw)throw std::runtime_error("Cannot read command arguments");
    for(int i=0;i<argc;++i)args.emplace_back(raw[i]);
    LocalFree(raw);
    wchar_t exe[32768];
    auto n=GetModuleFileNameW(nullptr,exe,32768);
    if(!n || n==32768)throw std::runtime_error("Cannot locate the application");
    appDir=Path(exe).parent_path();
#else
    for(int i=0;i<argc;++i)args.emplace_back(argv[i]);
    appDir=fs::canonical("/proc/self/exe").parent_path();
#endif
    return run(args);
} catch(const std::exception &e) {
    std::cerr<<"Make Voxel Object - "<<e.what()<<'\n';
    return 1;
}
