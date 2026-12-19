// SPDX-License-Identifier: MIT
#pragma once
#include <stdbool.h>

bool is_aero_keyboard(int hid);
int translate_reports(int hid, int output);
