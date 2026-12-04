#include "helpers/base.h"

#include <tvec.h>

typedef enum : uint8_t {
	ColorRed = 0,
	ColorOrange,
	ColorYellow,
	ColorGreen,
	ColorBlue,
	ColorViolet,
	ColorUnknown,
	ColorMax,
} Color;

typedef Color ColorD4;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(ColorD4)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */

typedef TVEC_TYPENAME(ColorD4) ColorArray;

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
		case '?': {
			return ColorUnknown;
		}
		default: {
			return (        // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
			    Color)0xFF; // NOLINT(readability-magic-numbers)
		}
	}
}

static void free_colors_array(ColorArray* array) {
	TVEC_FREE(ColorD4, array);
}

static uint64_t minimum_instructions_for_colors(const ColorArray* colors, tstr_view span) {

	UNUSED(colors);

	fprintf(stderr, "SPAN: '" TSTR_FMT "'\n", TSV_FMT_ARGS(span));

	if(span.len == 0) {
		ABORT_WITH_MESSAGE("invalid color span");
	}

	uint64_t best = span.len;

	// check for increasingly large patterns, starting at size 1 until len-1, as that is the maximum
	// that makes sense, repeating the length is useless
	for(size_t i = 0; i < span.len - 1; ++i) {

		// note this algorithm doesn't check if we could divide the string into multiple algorithms,
		// the statement in part makes that impossible, but maybe part 2 needs us to check that

		const size_t parts = i + 1;

		// ceil div
		const size_t total_subviews = (span.len + (parts - 1)) / parts;

		if(total_subviews == 0) {
			ABORT_WITH_MESSAGE("implementation error");
		}

		// no need for a dynamic array
		tstr_view* views = malloc(sizeof(tstr_view) * total_subviews);

		if(views == NULL) {
			ABORT_WITH_MESSAGE("OOM");
		}

		for(size_t j = 0; j < total_subviews; ++j) {
			if(j == total_subviews - 1) {
				views[j] = tstr_sub(span, parts * j, span.len - (parts * (j - 1)));
			} else {
				views[j] = tstr_sub(span, parts * j, parts);
			}
		}

		// the assigned colors array
		char* assigned_colors = malloc(sizeof(char) * parts);

		if(assigned_colors == NULL) {
			ABORT_WITH_MESSAGE("OOM");
		}

		for(size_t j = 0; j < parts; ++j) {
			assigned_colors[j] = '?';
		}

		bool valid = true;

		fprintf(stderr, "INDICES: %zu \n", parts);

		for(size_t j = 0; j < total_subviews; ++j) {
			fprintf(stderr, "\tview: %zu '" TSTR_FMT "'\n", j, TSV_FMT_ARGS(views[j]));

			const tstr_view* view = &(views[j]);

			if(j == 0) {
				// just assign all colors that are not ? in the input
				for(size_t k = 0; k < view->len; ++k) {
					if(view->data[k] != '?') {
						assigned_colors[k] = view->data[k];
					}
				}
			} else {
				const tstr_view* prev_view = &(views[j - 1]);

				// check if it's the same as the previous one, if we have one
				for(size_t k = 0; k < view->len; ++k) {
					if(view->data[k] != '?') {

						if(prev_view->data[k] != '?') {

							if(prev_view->data[k] != view->data[k]) {
								fprintf(stderr, "invalid: 2\n");
								valid = false;
								break;
							}
						} else {

							// use the assigned color, if one is assigned, else assign one
							if(assigned_colors[k] != '?') {
								if(assigned_colors[k] != view->data[k]) {
									fprintf(stderr, "invalid: 1\n");
									valid = false;
									break;
								}
							} else {
								assigned_colors[k] = view->data[k];
							}
						}
					} else {
						// if we have a ? it can be everything
					}
				}
			}
		}

		fprintf(stderr, "valid: %d %zu\n", valid, parts);

		if(valid) {
			if(parts < best) {
				best = parts;
			}
		}

		free(views);
		free(assigned_colors);
	}

	return best;
}

static DayResult solve_day04(const tstr* input, const bool is_example, const DayPart part) {

	uint64_t sum = 0;

	// TODO: just check, we don't need an array
	ColorArray colors = TVEC_EMPTY(ColorD4);

	tstr_view current_span = (tstr_view){.data = tstr_cstr(input), .len = 0};

	for(size_t i = 0; i < tstr_len(input); ++i) {

		const char character = tstr_cstr(input)[i];

		if(character == '\n') {
			if(TVEC_LENGTH(ColorD4, colors) != 0) {
				uint64_t local = minimum_instructions_for_colors(&colors, current_span);

				fprintf(stderr, "LOCAL: %zu \n", local);

				sum += local;
			}

			free_colors_array(&colors);
			colors = TVEC_EMPTY(ColorD4);
			current_span = (tstr_view){.data = tstr_cstr(input) + i + 1, .len = 0};

			continue;
		}

		Color parsed_color = parse_color_from_char(character);

		if(parsed_color >= ColorMax) {
			ABORT_WITH_MESSAGE("invalid color char");
		}
		current_span.len++;

		TvecResult push_res = TVEC_PUSH(ColorD4, &colors, parsed_color);

		if(push_res != TvecResultOk) {
			ABORT_WITH_MESSAGE("array push OOM");
		}
	}

	if(TVEC_LENGTH(ColorD4, colors) != 0) {
		uint64_t local = minimum_instructions_for_colors(&colors, current_span);

		fprintf(stderr, "LOCAL: %zu \n", local);

		sum += local;
	}

	free_colors_array(&colors);

	UNUSED(is_example);
	UNUSED(part);

	DayResult result = (DayResult)sum;

	return result;
}

static const DayStruct day04 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT_CONST("example_1.txt"),
            .second = TSTR_STATIC_LIT_CONST("example_2.txt"),
        },
    .solve_fn = solve_day04,
    .results = {.example =
                    {
                        .first = 16,
                        .second = -1,
                    },
                .real = {.first = {.has_result = false, .result = -1},
                         .second = {.has_result = false, .result = -1}}},
};

REGISTER_AOC_DAY(4, day04)
