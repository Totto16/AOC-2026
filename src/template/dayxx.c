#include "helpers/base.h"

DayResult solve_dayXX(const tstr* input, const bool is_example) {

	DayResult result = 0;

	return result;
}

const DayStruct dayXX = {
    .input = TSTR_STATIC_LIT("input.txt"),
    .examples =
        {
            .type = ExamplesTypeSeparate,
            .first = TSTR_STATIC_LIT("example_1.txt"),
            .second = TSTR_STATIC_LIT("example_2.txt"),
        },
    .solve_fn = solve_dayXX,
};

REGISTER_AOC_DAY(XX, dayXX)
