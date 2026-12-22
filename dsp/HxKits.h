/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER) */
/* the kits HEXER comes with: INIT and three SIGNATURE ones to learn from, each with its pattern */
#pragma once
#include "HxEngine.h"
namespace hxp
{
constexpr int NKIT = 4;
extern const char *const KIT_NAME[NKIT];
void factoryKit(int k, std::vector<float> &v, Pattern &p);
}
