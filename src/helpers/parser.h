#pragma once

#include <tstr.h>

TSTR_FUN_ATTRIBUTES TSTR_NODISCARD bool tstr_view_to_uint64_t(tstr_view view, uint64_t* out);

TSTR_FUN_ATTRIBUTES TSTR_NODISCARD bool tstr_view_to_int64_t(tstr_view view, int64_t* out);
