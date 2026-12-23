#ifndef MAD_COMPARE_H
#define MAD_COMPARE_H

#include "MadNavigation.h"
#include "MadRevision.h"
#include "MadTasks.h"

class MadEditFrame;

void MadCompareFiles(MadEditFrame &frame, MadTaskQueue &tasks,
                     const MadViewState &left, const MadViewState &right);

void MadCompareVersions(MadEditFrame &frame, MadTaskQueue &tasks,
                        const MadViewState &target, MadRevision::Source baseline);

#endif
