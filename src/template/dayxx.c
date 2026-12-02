#include "helpers/base.h"

DayResult solve_dayXX(const tstr* input, const bool is_example, const DayPart part) {

	DayResult result = 0;

	UNUSED(input);
	UNUSED(is_example);
	UNUSED(part);

	return result;
}

const DayStruct dayXX = {
    .input = (DayInputs){.type = InputTypeSingle,
                         .first = TSTR_STATIC_LIT("input.txt"),
                         .second = TSTR_STATIC_LIT("")},
    .examples =
        (DayExampleInputs){
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT("example_1.txt"),
            .second = TSTR_STATIC_LIT("example_2.txt"),
        },
    .solve_fn = solve_dayXX,
    .results =
        (DayResults){.example =
                         (ExampleResults){
                             .first = -1,
                             .second = -1,
                         },
                     .real =
                         (RealResults){.first = (RealResult){.has_result = false, .result = -1},
                                       .second = (RealResult){.has_result = false, .result = -1}}},
};

REGISTER_AOC_DAY(XX, dayXX)
