#include "helpers/base.h"

DayResult solve_dayXX(const tstr* input, const bool is_example, const DayPart part) {

	DayResult result = 0;

	return result;
}

const DayStruct dayXX = {
    .input = TSTR_STATIC_LIT("input.txt"),
    .examples =
        (DayExamples){
            .type = ExamplesTypeSeparate,
            .first = (DayExample){.expected = -1, .file = TSTR_STATIC_LIT("example_1.txt")},
            .second = (DayExample){.expected = -1, .file = TSTR_STATIC_LIT("example_2.txt")},
        },
    .solve_fn = solve_dayXX,
};

REGISTER_AOC_DAY(XX, dayXX)
