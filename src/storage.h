#pragma once
#include "model.h"

// Config lives as one JSON string in NVS. Works with any flash size.
void storageLoad(Config& cfg);
void storageSave(const Config& cfg);
