#include "helpers/base.h"

#include <tmap.h>
#include <tvec.h>

typedef enum : uint8_t {
	ButtonTypeAppend = 0,
	ButtonTypeMultiply,
	ButtonTypeDivide,
	ButtonTypeReplace,
	ButtonTypeOct,
	ButtonTypeBackspace,
} ButtonType;

typedef struct {
	uint8_t value;
	char literal;
} Digit;

typedef struct {
	Digit orig;
	Digit new;
} ReplaceNumber;

typedef struct {
	ButtonType type;
	union {
		Digit digit;
		uint64_t number;
		ReplaceNumber replace;
	} data;
} Button;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(Button)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */

typedef TVEC_TYPENAME(Button) ButtonArray;

// TODO: we need a set, a hashmap is sort of one but with some storage overhead xD
typedef struct {
	uint64_t number;
} NumberType;

typedef struct {
	bool _unused;
} Monostate;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(NumberType, number_type, Monostate, NumberMapImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_HASH_FUNC_SIG(NumberType, number_type) {
	return TMAP_HASH_SCALAR(key.number);
}

TMAP_EQ_FUNC_SIG(NumberType, number_type) {
	return key1.number == key2.number;
}

typedef TMAP_TYPENAME_MAP(NumberMapImpl) NumberMap;

typedef struct {
	uint64_t value;
	tstr str;
} Number;

static void free_number(Number* num) {
	tstr_free(&(num->str));
}

static Number number_from_tstr(tstr str) {
	uint64_t result = 0;
	bool res_ok = tstr_view_to_uint64_t(tstr_as_view(&str), &result);

	if(!res_ok) {
		ABORT_WITH_MESSAGE("number parse error");
	}

	return (Number){.str = str, .value = result};
}

static Number number_from_digit(const Digit* digit) {

	tstr str = tstr_from("");

	TStrResult res = tstr_push_char(&str, digit->literal);
	if(res != TStrResultOk) {
		ABORT_WITH_MESSAGE("string append error");
	}
	return (Number){.str = str, .value = (uint64_t)digit->value};
}

static Number number_dup(const Number* old) {

	tstr new_str = tstr_dup(&(old->str));

	if(tstr_is_null(&new_str)) {
		ABORT_WITH_MESSAGE("number parse error");
	}

	return (Number){.str = new_str, .value = old->value};
}

static void number_update_str(Number* num) {
	tstr_free(&(num->str));

	tstr new = tstr_from("");

	TStrResult res = tstr_fmt(&new, UINT64_T_FMT, num->value);

	if(res != TStrResultOk) {
		ABORT_WITH_MESSAGE("string from number error");
	}

	num->str = new;
}

static void number_update_value(Number* num) {
	uint64_t result = 0;
	bool res_ok = tstr_view_to_uint64_t(tstr_as_view(&(num->str)), &result);

	if(!res_ok) {
		ABORT_WITH_MESSAGE("number from string error");
	}

	num->value = result;
}

[[maybe_unused]] static void print_button(FILE* stream, const Button* button) {
	switch(button->type) {
		case ButtonTypeAppend: {
			fprintf(stream, "append %u '%c'", button->data.digit.value, button->data.digit.literal);

			break;
		}
		case ButtonTypeMultiply: {
			fprintf(stream, "multiply " UINT64_T_FMT " ", button->data.number);

			break;
		}
		case ButtonTypeDivide: {
			fprintf(stream, "divide " UINT64_T_FMT " ", button->data.number);

			break;
		}
		case ButtonTypeReplace: {
			fprintf(stream, "replace %u '%c' with %u '%c'", button->data.replace.orig.value,
			        button->data.replace.orig.literal, button->data.replace.new.value,
			        button->data.replace.new.literal);

			break;
		}
		case ButtonTypeOct: {
			fprintf(stream, "oct");

			break;
		}
		case ButtonTypeBackspace: {
			fprintf(stream, "bksp");

			break;
		}

		default: {
			ABORT_WITH_MESSAGE("invalid button type");
		}
	}
}

static void process_button(Number* acc, const Button* button) {
	switch(button->type) {
		case ButtonTypeAppend: {
			// [A]: When pressed, appends A to the displayed value. (If the displayed value was 0,
			// it is replaced with A instead.) So, if the screen currently shows 0, pushing [3] once
			// would change the value to 3, and pushing it a second time would change the value
			// to 33.

			if(acc->value == 0) {
				free_number(acc);
				*acc = number_from_digit(&(button->data.digit));
			} else {
				acc->value = (acc->value * 10) + button->data.digit.value;
				TStrResult res = tstr_push_char(&(acc->str), button->data.digit.literal);
				if(res != TStrResultOk) {
					ABORT_WITH_MESSAGE("string append error");
				}
			}

			break;
		}
		case ButtonTypeMultiply: {
			// [*A]: When pressed, multiplies the displayed value by A. If the screen currently
			// shows 0, pushing
			// [*11] once would leave the value as 0; if the screen currently shows 123, pushing
			// [*11] would change the value to 1353.

			if(acc->value == 0) {
				// no op
			} else {
				acc->value = acc->value * button->data.number;
				number_update_str(acc);
			}

			break;
		}
		case ButtonTypeDivide: {
			// [/A]: When pressed, divides the displayed value by A, rounded down. If the screen
			// currently shows 118, pushing [/7] would change the value to 16; pushing [/7] again
			// would change the value to 2.

			if(acc->value == 0) {
				// no op
			} else {
				acc->value = acc->value / button->data.number;
				number_update_str(acc);
			}

			break;
		}
		case ButtonTypeReplace: {
			// [A->B]: When pressed, replaces all instances of A in the
			// displayed value with B. If the screen currently shows 101, pushing [1->8] would
			// change the value to 808. If the screen currently shows 0, pushing [0->8] would change
			// the value to 8.

			for(size_t i = 0; i < tstr_len(&(acc->str)); ++i) {
				char* character = &(tstr_data(&(acc->str))[i]);

				if(*character == button->data.replace.orig.literal) {
					*character = button->data.replace.new.literal;
				}
			}
			number_update_value(acc);

			break;
		}
		case ButtonTypeOct: {
			// [oct]: When pressed, replaces the displayed value with the digits of
			// its octal representation. If the screen currently shows 123, pushing [oct] would
			// change the value to 173; pushing [oct] a second time would change the value to 255.

			tstr_free(&(acc->str));

			tstr new = tstr_from("");

			TStrResult res = tstr_fmt(&new, "%" PRIo64, acc->value);

			if(res != TStrResultOk) {
				ABORT_WITH_MESSAGE("octal string from number error");
			}

			acc->str = new;

			number_update_value(acc);

			break;
		}
		case ButtonTypeBackspace: {
			// [bksp]: When pressed, removes the rightmost digit of the displayed value. (If the
			// displayed value only had one digit, the value becomes 0 instead.) If the screen
			// currently shows 26, pushing [bksp] would change the value to 2; pushing [bksp] a
			// second time would change the value to 0, and pushing [bksp] again would leave the
			// value as 0.

			if(tstr_len(&(acc->str)) == 1) {
				free_number(acc);
				*acc = number_from_tstr(tstr_from("0"));
			} else {
				acc->value = acc->value / 10;
				char res = tstr_pop_char(&(acc->str));
				if(res == '\0') {
					ABORT_WITH_MESSAGE("string pop error");
				}
			}

			break;
		}

		default: {
			ABORT_WITH_MESSAGE("invalid button type");
		}
	}
}

// TODO: port this to the tstr library
static bool tstr_view_contains(tstr_view hay, tstr_view needle, size_t* pos) {

	if(needle.len > hay.len) {
		return false;
	}

	const size_t max_length = hay.len - needle.len;

	for(size_t i = 0; i < max_length; ++i) {

		tstr_view hay_part = (tstr_view){.data = hay.data + i, .len = needle.len};

		if(tstr_view_eq_view(hay_part, needle)) {
			if(pos != NULL) {
				*pos = i;
			}
			return true;
		}
	}

	return false;
}

static bool parse_button_from_str_view(tstr_view view, Button* out) {

	if(view.len < 3) {
		return false;
	}

	if(view.data[0] != '[') {
		return false;
	}

	if(view.data[view.len - 1] != ']') {
		return false;
	}

	tstr_view content = tstr_sub(view, 1, view.len - 2);

	if(content.len < 1) {
		return false;
	}

	if(tstr_view_eq_view(content, TSTR_VIEW_LIT("bksp"))) {
		*out = (Button){
		    .type = ButtonTypeBackspace,
		    .data = {},
		};
		return true;
	}

	if(tstr_view_eq_view(content, TSTR_VIEW_LIT("oct"))) {
		*out = (Button){
		    .type = ButtonTypeOct,
		    .data = {},
		};
		return true;
	}

	if(content.data[0] == '*' || content.data[0] == '/') {

		tstr_view number = tstr_sub_until_end(content, 1);

		if(number.len < 1) {
			return false;
		}

		uint64_t result = 0;
		bool res_ok = tstr_view_to_uint64_t(number, &result);

		if(!res_ok) {
			return false;
		}

		ButtonType type = content.data[0] == '*' ? ButtonTypeMultiply : ButtonTypeDivide;

		*out = (Button){.type = type, .data = {.number = result}};
		return true;
	}

	size_t pos = 0;
	if(tstr_view_contains(content, TSTR_VIEW_LIT("->"), &pos)) {

		tstr_view num1 = tstr_sub(content, 0, pos);

		if(num1.len != 1) {
			return false;
		}

		tstr_view num2 = tstr_sub_until_end(content, pos + 2);

		if(num2.len != 1) {
			return false;
		}

		uint64_t result1 = 0;
		bool res_ok = tstr_view_to_uint64_t(num1, &result1);

		if(!res_ok) {
			return false;
		}

		uint64_t result2 = 0;
		res_ok = tstr_view_to_uint64_t(num2, &result2);

		if(!res_ok) {
			return false;
		}

		*out = (Button){
		    .type = ButtonTypeReplace,
		    .data =
		        {
		            .replace =
		                {
		                    .orig =
		                        {
		                            .value = (uint8_t)result1,
		                            .literal = num1.data[0],
		                        },
		                    .new =
		                        {
		                            .value = (uint8_t)result2,
		                            .literal = num2.data[0],
		                        },
		                },
		        },
		};
		return true;
	}

	if(content.len != 1) {
		return false;
	}

	uint64_t result = 0;
	bool res_ok = tstr_view_to_uint64_t(content, &result);

	if(!res_ok) {
		return false;
	}

	*out = (Button){.type = ButtonTypeAppend,
	                .data = {
	                    .digit =
	                        {
	                            .literal = content.data[0],
	                            .value = (uint8_t)result,
	                        },
	                }};
	return true;
}

static bool add_number(NumberMap* set, const Number* num) {

	NumberType value = {.number = num->value};

	TmapInsertResult insert_result = TMAP_INSERT(NumberMapImpl, set, value, (Monostate){}, false);

	if(insert_result == TmapInsertResultOk) {
		return true;
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		return false;
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}
}

static void recursive_button_check_impl(const ButtonArray* const buttons, NumberMap* set,
                                        const Number* start, size_t depth) {

	const size_t buttons_length = TVEC_LENGTH(Button, *buttons);

	for(size_t i = 0; i < buttons_length; ++i) {
		const Button* button = TVEC_GET_AT(Button, buttons, i);

		Number process = number_dup(start);

		process_button(&process, button);

		if(tstr_len(&process.str) > 4) {
			// end condition, we have more than 4 digits
			free_number(&process);
			continue;
		} else if(start->value == process.value) {
			// other end condition, we don't change the number, no need to do this recursive step a
			// second time
			free_number(&process);
			continue;
		}

		bool new = add_number(set, &process);

		if(!new) {
			// other condition, we have this number already somehow, so don't teste paths starting
			// from there
			free_number(&process);
			continue;
		}

		recursive_button_check_impl(buttons, set, &process, depth + 1);

		free_number(&process);
	}
}

static void check_all_possible_combinations_part2(const ButtonArray* const buttons,
                                                  NumberMap* set) {

	Number start = number_from_tstr(tstr_from("0"));

	recursive_button_check_impl(buttons, set, &start, 0);

	free_number(&start);
}

static void check_all_possible_combinations_part1(const ButtonArray* const buttons,
                                                  NumberMap* set) {

	// there are two possibilities, recursive or iterative
	// i want to do both, but first for 3 it's easier to to the iterative, for bigger numbers it's
	// better to do recursive

	// Note: not using here, as part2 needs a recursive solution
	/* {
	    Number start = number_from_tstr(tstr_from("0"));

	    recursive_button_check_impl(buttons, set, 0, start);

	    free_number(&start);
	} */

	Number start = number_from_tstr(tstr_from("0"));

	const size_t buttons_length = TVEC_LENGTH(Button, *buttons);

	for(size_t i = 0; i < buttons_length; ++i) {
		const Button* button1 = TVEC_GET_AT(Button, buttons, i);

		Number process1 = number_dup(&start);

		process_button(&process1, button1);

		add_number(set, &process1);

		for(size_t j = 0; j < buttons_length; ++j) {
			const Button* button2 = TVEC_GET_AT(Button, buttons, j);

			Number process2 = number_dup(&process1);

			process_button(&process2, button2);

			add_number(set, &process2);

			for(size_t k = 0; k < buttons_length; ++k) {
				const Button* button3 = TVEC_GET_AT(Button, buttons, k);

				Number process3 = number_dup(&process2);

				process_button(&process3, button3);

				add_number(set, &process3);

				free_number(&process3);
			}

			free_number(&process2);
		}

		free_number(&process1);
	}

	free_number(&start);
}

static void free_set(NumberMap* set) {
	TMAP_FREE(NumberMapImpl, set);
}

static void free_buttons(ButtonArray* array) {
	TVEC_FREE(Button, array);
}

static DayResult solve_day05(const tstr* input, const bool is_example, const DayPart part) {

	ButtonArray buttons = TVEC_EMPTY(Button);

	tstr_split_iter split_iter_newline = tstr_split_init(tstr_as_view(input), "\n");

	while(true) {
		tstr_view part;

		bool split_succeeded = tstr_split_next(&split_iter_newline, &part);

		if(!split_succeeded) {
			break;
		}

		if(part.len == 0) {
			continue;
		}

		tstr_split_iter split_iter_space = tstr_split_init(part, " ");

		while(true) {
			tstr_view part2;

			bool split_succeeded = tstr_split_next(&split_iter_space, &part2);

			if(!split_succeeded) {
				break;
			}

			if(part2.len == 0) {
				continue;
			}

			Button button;
			bool res_ok = parse_button_from_str_view(part2, &button);

			if(!res_ok) {
				ABORT_WITH_MESSAGE("can't get button from view");
			}

			TvecResult push_res = TVEC_PUSH(Button, &buttons, button);

			if(push_res != TvecResultOk) {
				ABORT_WITH_MESSAGE("array push OOM");
			}
		}
	}

	NumberMap set = TMAP_EMPTY(NumberMapImpl);

	if(part == DayPart1) {
		check_all_possible_combinations_part1(&buttons, &set);
	} else {
		check_all_possible_combinations_part2(&buttons, &set);
	}

	free_buttons(&buttons);

	uint64_t sum = 0;

	TMAP_TYPENAME_ITER(NumberMapImpl)
	iter = TMAP_ITER_INIT(NumberMapImpl, &set);

	TMAP_TYPENAME_ENTRY(NumberMapImpl) value;

	while(TMAP_ITER_NEXT(NumberMapImpl, &iter, &value)) {
		sum = sum + value.key.number;
	}

	free_set(&set);

	DayResult result = DAY_RESULT_NUMBER(sum);

	UNUSED(is_example);

	return result;
}

static const DayStruct day05 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSingle,
            .first = TSTR_STATIC_LIT_CONST("example.txt"),
            .second = TSTR_STATIC_LIT_CONST(""),
        },
    .solve_fn = solve_day05,
    .results = {.example =
                    {
                        .first = DAY_RESULT_NUMBER_CONST(4268),
                        .second = DAY_RESULT_NUMBER_CONST(35332647),
                    },
                .real = {.first = {.has_result = true, .result = DAY_RESULT_NUMBER_CONST(17847)},
                         .second = {.has_result = true,
                                    .result = DAY_RESULT_NUMBER_CONST(44938430)}}},
};

REGISTER_AOC_DAY(5, day05)
