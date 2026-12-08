// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once
#include <string>
std::string linguaTranslate(const std::string &config, const std::string &text);
void linguaResetEngine();

std::string linguaCt2Translate(const std::string &path,const std::string &from,const std::string &to,const std::string &text);
void linguaCt2Reset();
