#include "helpers/base.h"

DayResult solve_day02(const tstr* input, const bool is_example, const DayPart part) {

	DayResult result = 0;

	UNUSED(input);
	UNUSED(is_example);
	UNUSED(part);

	result = -42;

	return result;
}

const DayStruct day02 = {
    .input = TSTR_STATIC_LIT("input.txt"),
    .examples =
        (DayExamples){
            .type = ExamplesTypeSeparate,
            .first = (DayExample){.expected = -1, .file = TSTR_STATIC_LIT("example_1.txt")},
            .second = (DayExample){.expected = -1, .file = TSTR_STATIC_LIT("example_2.txt")},
        },
    .solve_fn = solve_day02,
};

REGISTER_AOC_DAY(2, day02)
