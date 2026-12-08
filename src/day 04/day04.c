#include "helpers/base.h"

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

static uint64_t minimum_instructions_for_colors(tstr_view span) {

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

		if(parts >= best) {
			// we can't get better results
			continue;
		}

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
				const size_t last_length = span.len - (parts * j);
				if(last_length > parts) {
					ABORT_WITH_MESSAGE("implementation error");
				}
				views[j] = tstr_sub(span, parts * j, last_length);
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

		for(size_t j = 0; j < total_subviews; ++j) {

			const tstr_view* view = &(views[j]);

			if(view->len > parts) {
				ABORT_WITH_MESSAGE("implementation error");
			}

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
								valid = false;
								break;
							}
						} else {

							// use the assigned color, if one is assigned, else assign one
							if(assigned_colors[k] != '?') {
								if(assigned_colors[k] != view->data[k]) {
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

	if(part == DayPart1) {

		tstr_view current_span = (tstr_view){.data = tstr_cstr(input), .len = 0};

		for(size_t i = 0; i < tstr_len(input); ++i) {

			const char character = tstr_cstr(input)[i];

			if(character == '\n') {

				if(current_span.len != 0) {
					const uint64_t local = minimum_instructions_for_colors(current_span);

					sum += local;
				}

				current_span = (tstr_view){.data = tstr_cstr(input) + i + 1, .len = 0};

				continue;
			}

			Color parsed_color = parse_color_from_char(character);

			if(parsed_color >= ColorMax) {
				ABORT_WITH_MESSAGE("invalid color char");
			}
			current_span.len++;
		}

		if(current_span.len != 0) {
			const uint64_t local = minimum_instructions_for_colors(current_span);

			sum += local;
		}

	} else {

		tstr span = tstr_dup(input);
		size_t offset = 0;

		for(size_t i = 0; i < tstr_len(input); ++i) {

			const char character = tstr_cstr(input)[i];

			if(character == '\n') {
				continue;
			}

			Color parsed_color = parse_color_from_char(character);

			if(parsed_color >= ColorMax) {
				ABORT_WITH_MESSAGE("invalid color char");
			}
			tstr_data(&span)[offset] = character;
			++offset;
		}

		tstr_view view_span = tstr_as_view(&span);
		view_span.len = offset;

		const uint64_t local = minimum_instructions_for_colors(view_span);

		sum += local;

		tstr_free(&span);
	}

	UNUSED(is_example);

	DayResult result = DAY_RESULT_NUMBER(sum);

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
                        .first = DAY_RESULT_NUMBER_CONST(16),
                        .second = DAY_RESULT_NUMBER_CONST(16),
                    },
                .real = {.first = {.has_result = true, .result = DAY_RESULT_NUMBER_CONST(8117)},
                         .second = {.has_result = true, .result = DAY_RESULT_NUMBER_CONST(1898)}}},
};

REGISTER_AOC_DAY(4, day04)
