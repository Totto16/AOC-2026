#include "helpers/base.h"

typedef enum : uint8_t {
	LineTypeAbs = 0,
	LineTypeRel,
	LineTypeBtw,
	LineTypeMax,
} LineType;

typedef struct {
	tstr_view name;
} NodeName;

typedef struct {
	NodeName src;
	uint64_t x;
	uint64_t y;
} LineAbs;

typedef struct {
	NodeName src;
	int64_t rel_x;
	int64_t rel_y;
	NodeName rel_to;
} LineRel;

typedef struct {
	NodeName src;
	NodeName dest_start;
	NodeName dest_end;
} LineBtw;

typedef struct {
	LineType type;
	union {
		LineAbs abs;
		LineRel rel;
		LineBtw btw;
	} data;
} Line;

static bool is_valid_number_cont(const char character) {
	return character >= '0' && character <= '9';
}

static bool is_valid_number_start(const char character) {
	if(character >= '0' && character <= '9') {
		return true;
	}

	if(character == '-') {
		return true;
	}

	if(character == '+') {
		return true;
	}

	return false;
}

typedef enum : uint8_t {
	ParseStateInitial = 0,
	ParseStateDetection,
	ParseStateHaveAbs,
	ParseStateHaveRel,
	ParseStateHaveBtw,
} ParseState;

static Line parse_line_from_str(tstr_view input) {

	ParseState state = ParseStateInitial;
	uint8_t sub_state = 0;
	tstr_view acc = (tstr_view){.data = input.data, .len = 0};

	Line result = {.type = LineTypeMax, .data = {}};
	NodeName src = {.name = TSTR_EMPTY_VIEW};

	for(size_t i = 0; i < input.len; ++i) {
		const char character = input.data[i];

		switch(state) {
			case ParseStateInitial: {
				if(character == ' ') {
					src.name = acc;
					acc = (tstr_view){.data = input.data + i, .len = 0};
					state = ParseStateDetection;
				} else {
					acc.len++;
				}
				break;
			}
			case ParseStateDetection: {
				if(acc.len == 0) {
					if(character != 'i') {
						return (Line){.type = LineTypeMax, .data = {}};
					}
					acc.len++;
				} else if(acc.len == 1) {
					if(character != 's') {
						return (Line){.type = LineTypeMax, .data = {}};
					}
					acc.len++;
				} else if(acc.len == 2) {
					if(character != ' ') {
						return (Line){.type = LineTypeMax, .data = {}};
					}
					acc.len++;
				} else {
					if(character == 'a') {
						state = ParseStateHaveAbs;
						result = (Line){
						    .type = LineTypeAbs,
						    .data =
						        {
						            .abs =
						                {
						                    .src = src,
						                    .x = 0,
						                    .y = 0,
						                },
						        },
						};

						// skip to the numbers
						const tstr_view check_pattern = TSTR_VIEW_LIT("at ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
					} else if(character == 'b') {
						state = ParseStateHaveBtw;
						result = (Line){
						    .type = LineTypeBtw,
						    .data =
						        {
						            .btw =
						                {
						                    .src = src,
						                    .dest_start = {.name = TSTR_EMPTY_VIEW},
						                    .dest_end = {.name = TSTR_EMPTY_VIEW},
						                },
						        },
						};

						// skip to the letters
						const tstr_view check_pattern = TSTR_VIEW_LIT("between ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};

					} else if(is_valid_number_start(character)) {
						state = ParseStateHaveRel;
						result = (Line){
						    .type = LineTypeRel,
						    .data =
						        {
						            .rel =
						                {
						                    .src = src,
						                    .rel_x = 0,
						                    .rel_y = 0,
						                    .rel_to = {.name = TSTR_EMPTY_VIEW},
						                },
						        },
						};

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i, .len = 1};
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				}

				break;
			}
			case ParseStateHaveAbs: {
				if(sub_state == 0) {
					if(is_valid_number_cont(character)) {
						acc.len++;
					} else if(character == ',') {

						uint64_t num = 0;
						bool res_ok = tstr_view_to_uint64_t(acc, &num);

						if(!res_ok) {
							ABORT_WITH_MESSAGE("can't get uint64_t from view");
						}

						result.data.abs.x = num;

						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
						sub_state = 1;
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else if(sub_state == 1) {
					if(is_valid_number_cont(character)) {
						acc.len++;

						if(i + 1 == input.len) {
							uint64_t num = 0;
							bool res_ok = tstr_view_to_uint64_t(acc, &num);

							if(!res_ok) {
								ABORT_WITH_MESSAGE("can't get uint64_t from view:"
								                   "'" TSTR_FMT "'",
								                   TSV_FMT_ARGS(acc));
							}

							result.data.abs.y = num;

							acc = (tstr_view){.data = input.data + i, .len = 0};
							sub_state = 2;
						}
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else {
					return (Line){.type = LineTypeMax, .data = {}};
				}

				break;
			}
			case ParseStateHaveRel: {
				if(sub_state == 0) {
					if(is_valid_number_cont(character)) {
						acc.len++;
					} else if(character == ',') {

						int64_t num = 0;
						bool res_ok = tstr_view_to_int64_t(acc, &num);

						if(!res_ok) {
							ABORT_WITH_MESSAGE("can't get int64_t from view:"
							                   "'" TSTR_FMT "'",
							                   TSV_FMT_ARGS(acc));
						}

						result.data.rel.rel_x = num;

						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
						sub_state = 1;
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else if(sub_state == 1) {
					if(acc.len == 0) {
						if(!is_valid_number_start(character)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}
						acc.len++;
					} else if(is_valid_number_cont(character)) {
						acc.len++;
					} else if(character == ' ') {

						int64_t num = 0;
						bool res_ok = tstr_view_to_int64_t(acc, &num);

						if(!res_ok) {
							ABORT_WITH_MESSAGE("can't get int64_t from view:"
							                   "'" TSTR_FMT "'",
							                   TSV_FMT_ARGS(acc));
						}

						result.data.rel.rel_y = num;

						sub_state = 2;

						// skip to the final letter
						const tstr_view check_pattern = TSTR_VIEW_LIT(" from ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else if(sub_state == 2) {

					acc.len++;

					if(i + 1 == input.len) {
						result.data.rel.rel_to = (NodeName){.name = acc};

						acc = (tstr_view){.data = input.data + i, .len = 0};
						sub_state = 3;
					}

				} else {
					return (Line){.type = LineTypeMax, .data = {}};
				}

				break;
			}
			case ParseStateHaveBtw: {
				if(sub_state == 0) {
					if(character == ' ') {

						result.data.btw.dest_start = (NodeName){.name = acc};

						sub_state = 1;

						// skip to the final letter
						const tstr_view check_pattern = TSTR_VIEW_LIT(" and ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};

					} else {
						acc.len++;
					}
				} else if(sub_state == 1) {

					acc.len++;

					if(i + 1 == input.len) {
						result.data.btw.dest_end = (NodeName){.name = acc};

						acc = (tstr_view){.data = input.data + i, .len = 0};
						sub_state = 2;
					}

				} else {
					return (Line){.type = LineTypeMax, .data = {}};
				}

				break;
			}
			default: {
				return (Line){.type = LineTypeMax, .data = {}};
			}
		}
	}

	if(result.type == LineTypeAbs) {
		if(sub_state != 2) {
			return (Line){.type = LineTypeMax, .data = {}};
		}
	} else if(result.type == LineTypeRel) {
		if(sub_state != 3) {
			return (Line){.type = LineTypeMax, .data = {}};
		}
	} else if(result.type == LineTypeBtw) {
		if(sub_state != 2) {
			return (Line){.type = LineTypeMax, .data = {}};
		}
	}

	return result;
}

[[maybe_unused]] static void print_line(FILE* stream, const Line* line) {
	switch(line->type) {
		case LineTypeAbs: {
			fprintf(stream, "abs " TSTR_FMT " " UINT64_T_FMT "," UINT64_T_FMT,
			        TSV_FMT_ARGS(line->data.abs.src.name), line->data.abs.x, line->data.abs.y);

			break;
		}
		case LineTypeRel: {
			fprintf(stream, "rel " TSTR_FMT " " INT64_T_FMT "," INT64_T_FMT " to " TSTR_FMT,
			        TSV_FMT_ARGS(line->data.rel.src.name), line->data.rel.rel_x,
			        line->data.rel.rel_y, TSV_FMT_ARGS(line->data.rel.rel_to.name));

			break;
		}
		case LineTypeBtw: {
			fprintf(stream, "btw " TSTR_FMT " -> " TSTR_FMT " and " TSTR_FMT,
			        TSV_FMT_ARGS(line->data.btw.src.name),
			        TSV_FMT_ARGS(line->data.btw.dest_start.name),
			        TSV_FMT_ARGS(line->data.btw.dest_end.name));

			break;
		}

		default: {
			ABORT_WITH_MESSAGE("invalid line type");
		}
	}
}

static DayResult solve_day07(const tstr* input, const bool is_example, const DayPart part) {

	tstr_split_iter split_iter = tstr_split_init(tstr_as_view(input), "\n");

	while(true) {
		tstr_view part;

		bool split_succeeded = tstr_split_next(&split_iter, &part);

		if(!split_succeeded) {
			break;
		}

		if(part.len == 0) {
			continue;
		}

		Line line = parse_line_from_str(part);

		if(line.type >= LineTypeMax) {
			ABORT_WITH_MESSAGE("invalid input");
		}

		fprintf(stderr, "Parsed line: ");
		print_line(stderr, &line);
		fprintf(stderr, "\n");
	}

	UNUSED(is_example);
	UNUSED(part);

	DayResult result = DAY_RESULT_NUMBER(0);

	return result;
}

static const DayStruct day07 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT_CONST("example_1.txt"),
            .second = TSTR_STATIC_LIT_CONST("example_2.txt"),
        },
    .solve_fn = solve_day07,
    .results = {.example =
                    {
                        .first = DAY_RESULT_NUMBER_CONST(-1),
                        .second = DAY_RESULT_NUMBER_CONST(-1),
                    },
                .real = {.first = {.has_result = false, .result = DAY_RESULT_NUMBER_CONST(-1)},
                         .second = {.has_result = false, .result = DAY_RESULT_NUMBER_CONST(-1)}}},
};

REGISTER_AOC_DAY(7, day07)
