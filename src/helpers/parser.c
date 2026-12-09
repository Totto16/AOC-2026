#include "./parser.h"

// TODO(Totto): upstream this
TSTR_FUN_ATTRIBUTES TSTR_NODISCARD bool tstr_view_to_uint64_t(tstr_view view, uint64_t* out) {
	if(view.len == 0) {
		return false;
	}

	size_t i = 0;

	if(view.data[0] == '+') {
		i++;
	}

	if(i == view.len) {
		return false;
	}

	// TODO(Totto): detect overflow and report it, also in the _int version upstream
	uint64_t result = 0;
	for(; i < view.len; i++) {
		if(view.data[i] < '0' || view.data[i] > '9') {
			return false;
		}
		result = (result * 10) + (view.data[i] - '0'); // NOLINT(readability-magic-numbers)
	}

	*out = result;
	return true;
}

// TODO(Totto): upstream this
TSTR_FUN_ATTRIBUTES TSTR_NODISCARD bool tstr_view_to_int64_t(tstr_view view, int64_t* out) {
	if(view.len == 0) {
		return false;
	}

	int64_t sign = 1;
	size_t i = 0;

	if(view.data[0] == '-') {
		sign = -1;
		i++;
	} else if(view.data[0] == '+') {
		i++;
	}

	if(i == view.len) {
		return false;
	}

	// TODO(Totto): detect overflow and report it, also in the _int version upstream
	int64_t result = 0;
	for(; i < view.len; i++) {
		if(view.data[i] < '0' || view.data[i] > '9') {
			return false;
		}
		result = (result * 10) + (view.data[i] - '0'); // NOLINT(readability-magic-numbers)
	}

	*out = result * sign;
	return true;
}
