#pragma once
#include "sculpted.hpp"

namespace clearing::botany {
// Native parts use -1..-5. -9 keeps a parent frame drawn by the field.
// Lower tags instance a blade-bearing twig in the local +Z direction.
struct Fine {
    Prepared packet{Garden{}};
    struct Block {
        Specimen shape;
        Prepared::Words packed,surface;
    };
    using Key=std::tuple<unsigned,unsigned,unsigned,unsigned,bool,bool>;
    std::map<Key,std::shared_ptr<const Block>> blocks;
    CrownStyle style{};
    std::shared_ptr<const Kit> kit;
    size_t surfaceBytes{};
    size_t nativeBytes{},sprayBytes{},hierarchyBytes{},reused{};
    static Specimen shoot(unsigned species,unsigned variant,unsigned profile);
    static Specimen reference(unsigned seed);
    Fine()=default;
    Fine(const Garden &,const Orchard &,Arrangement,bool bare,bool hide,const Fine &previous);
};
}
