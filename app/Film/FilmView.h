//
//  Created by niihuel on 2026/12/26.
//  Copyright (c) 2026 niihuel. All rights reserved.
//

#pragma once

#include "Morphglass/Controllers/ViewController.h"

// The film of the website's landing: the showcase of the components in a phone, which a finger works with
// real touches. It begins next to the phone's tab bar, goes back until the phone is whole, and ends with the
// same showcase in a window. The page says how far it is, one unit for each of its shots, in
// `window.morphglassFilm`; `?at=` stands for it in a picture.
std::shared_ptr<morphglass::ViewController> makeFilmViewController();
