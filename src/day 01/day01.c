#include "helpers/base.h"

DayResult solve_day01(const tstr* input, const bool is_example) {

	DayResult result = 0;

	return result;
}

const DayStruct day01 = {
    .input = TSTR_STATIC_LIT("input.txt"),
    .examples={
        .type = ExamplesTypeSeparate,
        .first= TSTR_STATIC_LIT("example_1.txt"), 
        .second=TSTR_STATIC_LIT("example_2.txt"), 
    }
    solve_fn = solve_day01,
};

REGISTER_AOC_DAY(1, day01)
