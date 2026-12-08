#include "helpers/base.h"

#include <tvec.h>

typedef enum : uint8_t {
	ColorRed = 0,
	ColorOrange,
	ColorYellow,
	ColorGreen,
	ColorBlue,
	ColorViolet,
	ColorMax,
} Color;

typedef Color ColorD2;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(ColorD2)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */

typedef TVEC_TYPENAME(ColorD2) ColorArray;

static Color parse_color_from_char(const char input) {
	switch(input) {
		case 'r': {
			return ColorRed;
		}
		case 'o': {
			return ColorOrange;
		}
		case 'y': {
			return ColorYellow;
		}
		case 'g': {
			return ColorGreen;
		}
		case 'b': {
			return ColorBlue;
		}
		case 'v': {
			return ColorViolet;
		}
		default: {
			return (        // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
			    Color)0xFF; // NOLINT(readability-magic-numbers)
		}
	}
}

static void free_colors_array(ColorArray* array) {
	TVEC_FREE(ColorD2, array);
}

static DayResult solve_part1(const tstr* input) {

	ColorArray colors = TVEC_EMPTY(ColorD2);

	for(size_t i = 0; i < tstr_len(input); ++i) {

		const char character = tstr_cstr(input)[i];

		if(character == ' ' || character == '\n') {
			continue;
		}

		Color parsed_color = parse_color_from_char(character);

		if(parsed_color >= ColorMax) {
			ABORT_WITH_MESSAGE("invalid color char");
		}

		TvecResult push_res = TVEC_PUSH(ColorD2, &colors, parsed_color);

		if(push_res != TvecResultOk) {
			ABORT_WITH_MESSAGE("array push OOM");
		}
	}

	Color current_pos = ColorRed;
	uint64_t sum = 0;

	for(size_t i = 0; i < TVEC_LENGTH(ColorD2, colors); ++i) {
		const Color* value = TVEC_GET_AT(ColorD2, &colors, i);

		size_t travel = (((*value) + ColorMax) - current_pos) % ColorMax;
		current_pos = *value;
		if(travel == 0) {
			travel = ColorMax;
		}
		sum += travel;
	}

	DayResult result = DAY_RESULT_NUMBER(sum);

	free_colors_array(&colors);

	return result;
}

static DayResult solve_part2(const tstr* input) {

	size_t color_count[ColorMax] = {};
	for(size_t i = 0; i < ColorMax; ++i) {
		color_count[i] = 0;
	}

	for(size_t i = 0; i < tstr_len(input); ++i) {

		const char character = tstr_cstr(input)[i];

		if(character == ' ' || character == '\n') {
			continue;
		}

		Color parsed_color = parse_color_from_char(character);

		if(parsed_color >= ColorMax) {
			ABORT_WITH_MESSAGE("invalid color char");
		}

		color_count[parsed_color] += 1;
	}

	Color current_pos = ColorRed;
	uint64_t sum = 0;

	while(true) {

		Color best_color = current_pos;
		bool found = false;
		for(size_t i = 0; i < ColorMax; ++i) {
			if(color_count[best_color] != 0) {

				size_t travel = (((best_color) + ColorMax) - current_pos) % ColorMax;
				current_pos = best_color;
				if(travel == 0) {
					travel = ColorMax;
				}
				sum += travel;
				color_count[best_color] -= 1;
				found = true;
				break;
			}

			best_color = (Color)((current_pos + ColorMax - i) % ColorMax);
		}

		if(!found) {
			break;
		}
	}

	DayResult result = DAY_RESULT_NUMBER(sum);

	return result;
}

static DayResult solve_day02(const tstr* input, const bool is_example, const DayPart part) {

	UNUSED(is_example);

	if(part == DayPart1) {
		return solve_part1(input);
	}
	return solve_part2(input);
}

static const DayStruct day02 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT_CONST("example_1.txt"),
            .second = TSTR_STATIC_LIT_CONST("example_2.txt"),
        },
    .solve_fn = solve_day02,
    .results = {.example =
                    {
                        .first = DAY_RESULT_NUMBER_CONST(16),
                        .second = DAY_RESULT_NUMBER_CONST(32),
                    },
                .real = {.first = {.has_result = true, .result = DAY_RESULT_NUMBER_CONST(3701)},
                         .second = {.has_result = true, .result = DAY_RESULT_NUMBER_CONST(6091)}}},
};

REGISTER_AOC_DAY(2, day02)
