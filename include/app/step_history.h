#ifndef STEP_HISTORY_H
#define STEP_HISTORY_H

#include "algo/algorithm_step.h"
#include "core/sequence.h"

template <class K>
using StepHistory = MutableArraySequence<AlgorithmStep<K>>;

template <class K>
StepHandler<K> append_steps_to(StepHistory<K>& history) {
    return [&history](const AlgorithmStep<K>& step) { history.append(step); };
}

#endif
