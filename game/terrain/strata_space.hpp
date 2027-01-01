#pragma once
#include "space_query.hpp"
#include "excavation.hpp"
#include "rock_passage.hpp"

namespace spatial {
// Read one finite box from a single accepted chart, in chart coordinates.
// The caller supplies the active subtractions and their common generation.
// Join neighbouring charts as separate inputs to SpaceGraph.
SpaceRegion measureSpace(const Strata &,Box,Revision edits=0,const CutSupport *cuts=nullptr,
                         const RockPassage *passage=nullptr,bool open=false);
} // namespace spatial
