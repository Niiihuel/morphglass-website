//
//  Created by niihuel on 2026/12/28.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#pragma once

#include "Morphglass/Controllers/ViewController.h"

// The figures of a panel of the page of the performance, with the library's own charts. The page has them
// beside its own drawing (performance.py), in `data-chart`, and says with `Module._performance_show` which
// panel this lies on and which of its metrics shows.
std::shared_ptr<morphglass::ViewController> makePerformanceViewController();
