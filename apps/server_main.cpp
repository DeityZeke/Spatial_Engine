#include "session_net.hpp"
#ifdef ASLW_LOAD_PACK
#include "forest_pack.hpp"
#endif

int main(int argc,char **argv) {
#ifdef ASLW_LOAD_PACK
    clearing::forest::configurePack();
#endif
    return clearing::shared::runServer(argc,argv);
}
