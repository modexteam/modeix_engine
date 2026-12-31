#pragma once

#include "Build.h"

BOOL ValidateMergeLinearSize(const Fvector& merged, const Fvector& orig1, const Fvector& orig2, int iAxis);
void MakeCube(Fbox& BB_dest, const Fbox& BB_src);
BOOL NeedMerge(vecFace& subdiv, Fbox& bb_base);
