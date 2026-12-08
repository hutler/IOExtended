#include "IOPartitionIndex.h"
AIOPartitionIndex::AIOPartitionIndex()
{
#if WITH_EDITOR
	SetIsSpatiallyLoaded(false);
#endif
}
