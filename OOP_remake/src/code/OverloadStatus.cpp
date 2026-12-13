#include "../headers/OverloadStatus.h"
#include "../headers/GameState.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

bool OverloadStatus::merge(const IStatus& other) {
    return other.type() == type();
}
