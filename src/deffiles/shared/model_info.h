/* Model bounds and the file descriptor for each supported level of detail. */

#ifndef CONVERTER_MODEL_INFO_H
#define CONVERTER_MODEL_INFO_H

#include "skelmodel_types.h"

// Each model format supplies its own level-of-detail limit.
struct ModelInfo {
	ModelLod lods[MAX_LODS];
	float mins[3];
	float maxs[3];
};

#endif
