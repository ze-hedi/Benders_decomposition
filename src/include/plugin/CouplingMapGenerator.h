#pragma once

#include "utilities/common/common.h"

class CouplingMapGenerator
{
public:
    /*!
     *  \brief Builds the maps from subproblem names to their constraints files
     *  Warning : this is heavily dependent on the coupling_map input file format
     *
     *  Subproblem names are "<prefix>_<num>.<ext>", e.g. "sub_0.mps": <num> is between the
     *  first '_' and the first '.', and the constraints file is
     *  "constraints/constraints_<num>.<ext>". The master is skipped.
     *
     *  \param coupling_map              : map from subproblem name to variable map
     *  \param subproblem_constraint_map : filled with subproblem -> constraints file
     *  \param constraints_coupling_map  : filled with constraints file -> variable map
     */
    static void BuildSubProblemConstraintMap(const CouplingMap& coupling_map,
                                             SubProblemConstraintMap& subproblem_constraint_map,
                                             CouplingMap& constraints_coupling_map);
};
