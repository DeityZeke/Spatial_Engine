#include "technical.hpp"
#include <filesystem>
#include <stdexcept>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace clearing::ui {
using Path=std::filesystem::path;
std::string checkRays(const Path &);
std::string checkMasks(const Path &);
std::string checkPitches();
std::string checkFaces(const Path &,const Path &);
std::string checkLevels();
std::string checkStream();
std::string checkLoopback();
std::string checkCombined();

std::string runDiagnostic(unsigned index) {
    // These independent comparisons own disposable inputs. They cannot
    // mutate the active session, write its checkpoints or change its clock.
    wchar_t executable[32768];
    auto len=GetModuleFileNameW(nullptr,executable,std::size(executable));
    if(!len || len==std::size(executable))throw std::runtime_error("Cannot locate the graphical client");
    const auto dir=Path(executable).parent_path();
    auto stove=dir/"examples"/"Cast_iron_stove.mvx";
    if(!exists(stove))stove=dir/"Cast_iron_stove.mvx";
    if(!exists(stove))stove=dir.parent_path()/"examples"/"Cast_iron_stove.mvx";
    switch(index) {
    case 0:return checkRays(stove);
    case 1:return checkMasks(dir/"sx_bits.spv");
    case 2:return checkPitches();
    case 3:return checkFaces(dir,stove);
    case 4:return checkLevels();
    case 5:return checkStream();
    case 6:return checkLoopback();
    case 7:return checkCombined();
    default:throw std::out_of_range("Unknown comparison");
    }
}
}
