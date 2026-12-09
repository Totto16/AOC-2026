#include "helpers/base.h"

static DayResult solve_dayXX(const tstr* input, const bool is_example, const DayPart part) {

	DayResult result = DAY_RESULT_NUMBER(0);

	UNUSED(input);
	UNUSED(is_example);
	UNUSED(part);

	return result;
}

static const DayStruct dayXX = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT_CONST("example_1.txt"),
            .second = TSTR_STATIC_LIT_CONST("example_2.txt"),
        },
    .solve_fn = solve_dayXX,
    .results = {.example =
                    {
                        .first = DAY_RESULT_NUMBER_CONST(-1),
                        .second = DAY_RESULT_NUMBER_CONST(-1),
                    },
                .real = {.first = {.has_result = false, .result = DAY_RESULT_NUMBER_CONST(-1)},
                         .second = {.has_result = false, .result = DAY_RESULT_NUMBER_CONST(-1)}}},
};

REGISTER_AOC_DAY(XX, dayXX)
