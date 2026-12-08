#include "./base.h"

#include <stdint.h>
#include <unistd.h>

#include <tjson.h>
#include <tvec.h>

DayStruct g_days[DAYS_IN_AOC] = {0}; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

bool run_day_by_number(size_t num, CliOptions options) {

	if(num >= DAYS_IN_AOC) {
		tcolored_cio_fprintf(
		    stderr, COLOR_RED "Day to high:" COLOR_YELLOW " " SIZE_T_FMT "\n" COLOR_RESET, num);
		return false;
	}

	if(!can_run_day_by_number(num)) {
		tcolored_cio_fprintf(
		    stderr, COLOR_RED "Day can't be run:" COLOR_YELLOW " " SIZE_T_FMT "\n" COLOR_RESET,
		    num);
		return false;
	}

	const DayStruct* day = &(g_days[num]);

	if(day->solve_fn == NULL) {
		tcolored_cio_fprintf(
		    stderr, COLOR_RED "Day is undefined:" COLOR_YELLOW " " SIZE_T_FMT "\n" COLOR_RESET,
		    num);
		return false;
	}

	return run_day(day, num, options);
}

static size_t part_to_human_readable(DayPart part) {
	return ((size_t)part) + 1;
}

static tstr get_abs_file_path(size_t day_num, tstr_static name) {
	tstr result = tstr_from("");

	TStrResult res =
	    tstr_fmt(&result, "src/day %02zu/" TSTR_FMT, day_num, TSTR_STATIC_FMT_ARGS(name));

	if(res != TStrResultOk) {
		tstr_free(&result);
		ABORT_WITH_MESSAGE("OOM in string concatenation");
	}

	return result;
}

static tstr get_abs_file_folder(size_t day_num) {
	tstr result = tstr_from("");

	TStrResult res = tstr_fmt(&result, "src/day %02zu", day_num);

	if(res != TStrResultOk) {
		tstr_free(&result);
		ABORT_WITH_MESSAGE("OOM in string concatenation");
	}

	return result;
}

bool can_run_day_by_number(size_t num) {
	if(num >= DAYS_IN_AOC) {
		return false;
	}

	tstr abs_folder_path = get_abs_file_folder(num);

	int res = access(tstr_cstr(&abs_folder_path), X_OK);

	tstr_free(&abs_folder_path);

	return (res == 0);
}

static void flush_io(void) {
	fflush(stdout);
	fflush(stderr);
}

static bool run_example_impl(const DayStruct* const day, const size_t day_num, CliOptions options,
                             DayPart part) {

	tstr_static example_file =
	    (day->examples.type == InputTypeSeparate)
	        ? (part == DayPart1 // NOLINT(readability-avoid-nested-conditional-operator)
	               ? day->examples.first
	               : day->examples.second)
	        : day->examples.first;

	DayResult expected_result =
	    part == DayPart1 ? day->results.example.first : day->results.example.second;

	// NOTE: this is not freed, as it is statically allocated (a tstr_Static probably, and it is
	// also needed later, as we could run the same example multiple times with different inputs)

	tstr abs_file_path = get_abs_file_path(day_num, example_file);

	if(tstr_is_null(&abs_file_path)) {
		tcolored_cio_fprintf(
		    stderr,
		    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
		              "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		              " Couldn't resolve example path for: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW
		              "'\n" COLOR_RESET,
		    day_num, part_to_human_readable(part), TSTR_STATIC_FMT_ARGS(example_file));

		return false;
	}

	tstr example_content = tstr_read_file(tstr_cstr(&abs_file_path));

	if(tstr_is_null(&example_content)) {
		tcolored_cio_fprintf(stderr,
		                     COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED
		                               " at " COLOR_YELLOW "part" COLOR_CYAN
		                               " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		                               " Example File not found: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW
		                               "'\n" COLOR_RESET,
		                     day_num, part_to_human_readable(part), TSTR_FMT_ARGS(abs_file_path));

		tstr_free(&abs_file_path);
		return false;
	}

	if(tstr_len(&example_content) == 0) {

		tcolored_cio_fprintf(stderr,
		                     COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED
		                               " at " COLOR_YELLOW "part" COLOR_CYAN
		                               " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		                               " Example File is empty: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW
		                               "'\n" COLOR_RESET,
		                     day_num, part_to_human_readable(part), TSTR_FMT_ARGS(abs_file_path));

		tstr_free(&abs_file_path);
		return false;
	}

	tstr_free(&abs_file_path);

	flush_io();

	DayResult result = day->solve_fn(&example_content, true, part);

	flush_io();

	tstr_free(&example_content);

	if(!day_result_eq(&result, &expected_result)) {
		tcolored_cio_fprintf(
		    stderr,
		    COLOR_RED
		    "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW "part" COLOR_CYAN
		    " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		    " Example result is not equal: expected " COLOR_GREEN DAY_RESULT_FMT COLOR_YELLOW
		    " but got " COLOR_RED DAY_RESULT_FMT COLOR_YELLOW "\n" COLOR_RESET,
		    day_num, part_to_human_readable(part), USE_CUSTOM_FORMATTER(DayResult, expected_result),
		    USE_CUSTOM_FORMATTER(DayResult, result));

		free_day_result(&result);
		return false;
	}

	if(options.verbose) {
		tcolored_cio_fprintf(
		    stdout,
		    COLOR_WHITE "[VERBOSE] " COLOR_CYAN
		                "Example result for day " COLOR_PURPLE SIZE_T_FMT COLOR_CYAN
		                " at " COLOR_YELLOW "part" COLOR_PURPLE " " SIZE_T_FMT COLOR_CYAN
		                ": " COLOR_GREEN DAY_RESULT_FMT "\n" COLOR_RESET,
		    day_num, part_to_human_readable(part), USE_CUSTOM_FORMATTER(DayResult, result));
	}

	free_day_result(&result);

	return true;
}

static bool run_part_impl(const DayStruct* const day, const size_t day_num, CliOptions options,
                          DayPart part) {

	tstr_static input_file =
	    (day->input.type == InputTypeSeparate)
	        ? (part == DayPart1 ? // NOLINT(readability-avoid-nested-conditional-operator)
	               day->input.first
	                            : day->input.second)
	        : day->input.first;

	RealResult expected_result =
	    part == DayPart1 ? day->results.real.first : day->results.real.second;

	tstr abs_file_path = get_abs_file_path(day_num, input_file);

	if(tstr_is_null(&abs_file_path)) {
		tcolored_cio_fprintf(
		    stderr,
		    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
		              "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		              " Couldn't resolve path for: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW
		              "'\n" COLOR_RESET,
		    day_num, part_to_human_readable(part), TSTR_STATIC_FMT_ARGS(input_file));

		return false;
	}

	tstr content = tstr_read_file(tstr_cstr(&abs_file_path));

	if(tstr_is_null(&content)) {
		tcolored_cio_fprintf(
		    stderr,
		    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
		              "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		              " File not found: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW "'\n" COLOR_RESET,
		    day_num, part_to_human_readable(part), TSTR_FMT_ARGS(abs_file_path));

		tstr_free(&abs_file_path);
		return false;
	}

	if(tstr_len(&content) == 0) {
		tcolored_cio_fprintf(stderr,
		                     COLOR_RED
		                     "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
		                     "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		                     " File is empty: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW "'\n" COLOR_RESET,
		                     day_num, part_to_human_readable(part), TSTR_FMT_ARGS(abs_file_path));

		tstr_free(&abs_file_path);
		return false;
	}

	tstr_free(&abs_file_path);

	flush_io();

	DayResult result = day->solve_fn(&content, false, part);

	flush_io();

	tstr_free(&content);

	if(expected_result.has_result) {
		if(!day_result_eq(&result, &expected_result.result)) {
			tcolored_cio_fprintf(
			    stderr,
			    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
			              "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
			              " Result is not equal: expected " COLOR_GREEN DAY_RESULT_FMT COLOR_YELLOW
			              " but got " COLOR_RED DAY_RESULT_FMT COLOR_YELLOW "\n" COLOR_RESET,
			    day_num, part_to_human_readable(part),
			    USE_CUSTOM_FORMATTER(DayResult, expected_result.result),
			    USE_CUSTOM_FORMATTER(DayResult, result));

			free_day_result(&result);
			return false;
		}
	} else {

		if(options.strict) {
			tcolored_cio_fprintf(stderr,
			                     COLOR_RED
			                     "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
			                     "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
			                     " strict mode expects to have an expected result for this part "
			                     "\n" COLOR_RESET,
			                     day_num, part_to_human_readable(part));

			free_day_result(&result);

			return false;
		}
	}

	ColorType final_color =
	    options.verbose ? (expected_result.has_result ? COLOR_GREEN : COLOR_YELLOW) : COLOR_NONE;
	tstr_static color_str =
	    options.verbose
	        ? (expected_result.has_result ? TSTR_STATIC_LIT(" [ok]") : TSTR_STATIC_LIT(" [N/A]"))
	        : TSTR_STATIC_LIT("");

	tcolored_cio_fprintf(
	    stdout,
	    COLOR_CYAN "Result for day " COLOR_PURPLE SIZE_T_FMT COLOR_CYAN " at " COLOR_YELLOW
	               "part" COLOR_PURPLE " " SIZE_T_FMT COLOR_CYAN
	               ": " COLOR_GREEN DAY_RESULT_FMT COLOR_FMT TSTR_FMT "\n" COLOR_RESET,
	    day_num, part_to_human_readable(part), USE_CUSTOM_FORMATTER(DayResult, result), final_color,
	    TSTR_STATIC_FMT_ARGS(color_str));

	free_day_result(&result);

	return true;
}

typedef enum : bool {
	SourceTypeFile = true,
	SourceTypeString = false,
} SourceType;

typedef struct {
	SourceType type;
	tstr value;
	DayResult expected;
} Example;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(Example)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */
typedef TVEC_TYPENAME(Example) ExampleArray;

typedef struct {
	ExampleArray array;
} Examples;

typedef struct {
	bool present;
	Examples* examples;
} OptionalExample;

typedef struct {
	OptionalExample part_one;
	OptionalExample part_two;
} OptionalExamples;

static void get_optional_example_entry_from_json_impl(JsonValue value, Example* example) {

	IF_JSON_VALUE_IS_OBJECT_CONST_REF(&value) {

		{
			JsonString* type = json_get_string_from_tstr_view(TSTR_VIEW_LIT("type"));
			if(type == NULL) {
				ABORT_WITH_MESSAGE("internal error");
			}

			const JsonObjectEntry* type_entry = json_object_get_entry_by_key(object->obj, type);

			free_json_string(type);

			if(type_entry == NULL) {
				example->type = SourceTypeString;
			} else {
				JsonValue type_value = json_object_entry_get_value(type_entry);

				IF_JSON_VALUE_IS_NOT_STRING(type_value) {
					ABORT_WITH_MESSAGE("json format error");
				}

				JsonString* type_str = json_value_get_as_string(type_value);

				tstr str_value = json_string_get_as_str(type_str);

				if(tstr_is_null(&str_value)) {
					ABORT_WITH_MESSAGE("internal error");
				}

				if(tstr_eq_static_tstr(&str_value, TSTR_STATIC_LIT("file"))) {
					example->type = SourceTypeFile;
				} else if(tstr_eq_static_tstr(&str_value, TSTR_STATIC_LIT("string"))) {
					example->type = SourceTypeString;
				} else {
					ABORT_WITH_MESSAGE("json format error");
				}

				tstr_free(&str_value);
			}
		}

		{
			JsonString* input = json_get_string_from_tstr_view(TSTR_VIEW_LIT("input"));
			if(input == NULL) {
				ABORT_WITH_MESSAGE("internal error");
			}

			const JsonObjectEntry* input_entry = json_object_get_entry_by_key(object->obj, input);

			free_json_string(input);

			if(input_entry == NULL) {
				ABORT_WITH_MESSAGE("internal error");
			}
			JsonValue input_value = json_object_entry_get_value(input_entry);

			IF_JSON_VALUE_IS_NOT_STRING(input_value) {
				ABORT_WITH_MESSAGE("json format error");
			}

			JsonString* type_str = json_value_get_as_string(input_value);

			tstr str_value = json_string_get_as_str(type_str);

			if(tstr_is_null(&str_value)) {
				ABORT_WITH_MESSAGE("internal error");
			}

			example->value = str_value;
		}

		{
			JsonString* result = json_get_string_from_tstr_view(TSTR_VIEW_LIT("result"));
			if(result == NULL) {
				ABORT_WITH_MESSAGE("internal error");
			}

			const JsonObjectEntry* result_entry = json_object_get_entry_by_key(object->obj, result);

			free_json_string(result);

			if(result_entry == NULL) {
				ABORT_WITH_MESSAGE("internal error");
			}
			JsonValue result_value = json_object_entry_get_value(result_entry);

			IF_JSON_VALUE_IS_NUMBER_CONST(result_value) {

				example->expected = DAY_RESULT_NUMBER((DayResultNumber)number.value);
				goto ok;
			}

			IF_JSON_VALUE_IS_STRING_CONST(result_value) {
				tstr str_value = json_string_get_as_str(string);

				if(tstr_is_null(&str_value)) {
					ABORT_WITH_MESSAGE("internal error");
				}

				example->expected = DAY_RESULT_STRING(str_value);

				goto ok;
			}

			ABORT_WITH_MESSAGE("json format error");

		ok:
		}

		return;
	}

	ABORT_WITH_MESSAGE("json format error");
}

static void get_optional_example_from_json_impl(JsonValue value, Examples* examples) {

	IF_JSON_VALUE_IS_ARRAY_CONST_REF(&value) {

		const size_t array_size = json_array_get_size(array->arr);

		for(size_t i = 0; i < array_size; ++i) {

			const JsonValue* arr_value = json_array_get_at(array->arr, i);
			if(arr_value == NULL) {
				ABORT_WITH_MESSAGE("internal error");
			}

			Example* example_slot = TVEC_PUSH_SLOT(Example, &(examples->array));

			if(example_slot == NULL) {
				ABORT_WITH_MESSAGE("internal error");
			}

			*example_slot = (Example){
			    .type = SourceTypeString,
			    .value = tstr_from(""),
			    .expected = DAY_RESULT_NUMBER(0),
			};

			get_optional_example_entry_from_json_impl(*arr_value, example_slot);
		}

		return;
	}

	ABORT_WITH_MESSAGE("json format error");
}

static OptionalExamples get_optional_examples(const size_t day_num) {

	tstr_static examples_file = TSTR_STATIC_LIT("examples.json");

	tstr abs_file_path = get_abs_file_path(day_num, examples_file);

	if(tstr_is_null(&abs_file_path)) {
		tcolored_cio_fprintf(stderr,
		                     COLOR_RED
		                     "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		                     " Couldn't resolve path for: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW
		                     "'\n" COLOR_RESET,
		                     day_num, TSTR_STATIC_FMT_ARGS(examples_file));

		tstr_free(&abs_file_path);

		return (OptionalExamples){.part_one = {.present = false, .examples = NULL},
		                          .part_two = {.present = false, .examples = NULL}};
	}

	JsonParseResult res = json_value_parse_from_file(&abs_file_path);

	tstr_free(&abs_file_path);

	IF_JSON_PARSE_RESULT_IS_ERROR_IGN(res) {

		return (OptionalExamples){.part_one = {.present = false, .examples = NULL},
		                          .part_two = {.present = false, .examples = NULL}};
	}

	// TODO: use json_iterate instead of this manual approach
	//  TODO: use json schema to pre evaulate this

	JsonValue value = json_parse_result_get_as_ok(res);

	IF_JSON_VALUE_IS_OBJECT_CONST_REF(&value) {

		OptionalExamples result = {.part_one = {.present = true, .examples = NULL},
		                           .part_two = {.present = true, .examples = NULL}};

		result.part_one.examples = malloc(sizeof(Examples));
		if(result.part_one.examples == NULL) {
			ABORT_WITH_MESSAGE("internal error");
		}

		*result.part_one.examples = (Examples){.array = TVEC_EMPTY(Example)};

		result.part_two.examples = malloc(sizeof(Examples));
		if(result.part_two.examples == NULL) {
			ABORT_WITH_MESSAGE("internal error");
		}
		*result.part_two.examples = (Examples){.array = TVEC_EMPTY(Example)};

		JsonString* part1 = json_get_string_from_tstr_view(TSTR_VIEW_LIT("part1"));
		if(part1 == NULL) {
			ABORT_WITH_MESSAGE("internal error");
		}

		const JsonObjectEntry* part1_entry = json_object_get_entry_by_key(object->obj, part1);

		free_json_string(part1);

		if(part1_entry == NULL) {
			ABORT_WITH_MESSAGE("internal error");
		}

		JsonValue part1_value = json_object_entry_get_value(part1_entry);

		get_optional_example_from_json_impl(part1_value, result.part_one.examples);

		JsonString* part2 = json_get_string_from_tstr_view(TSTR_VIEW_LIT("part2"));
		if(part1 == NULL) {
			ABORT_WITH_MESSAGE("internal error");
		}

		const JsonObjectEntry* part2_entry = json_object_get_entry_by_key(object->obj, part2);

		free_json_string(part2);

		if(part2_entry == NULL) {
			ABORT_WITH_MESSAGE("internal error");
		}

		JsonValue part2_value = json_object_entry_get_value(part2_entry);

		get_optional_example_from_json_impl(part2_value, result.part_two.examples);

		free_json_value(&value);

		return result;
	}

	return (OptionalExamples){.part_one = {.present = false, .examples = NULL},
	                          .part_two = {.present = false, .examples = NULL}};
}

static void free_example(Example* example) {
	tstr_free(&(example->value));
	free_day_result(&(example->expected));
}

static void free_examples_array(ExampleArray* array) {
	for(size_t i = 0; i < TVEC_LENGTH(Example, *array); ++i) {
		Example* example = TVEC_GET_AT_MUT(Example, array, i);

		free_example(example);
	}

	TVEC_FREE(Example, array);
}

static void free_examples(Examples* examples) {

	if(examples == NULL) {
		return;
	}

	free_examples_array(&(examples->array));

	free(examples);
}

static void free_optional_examples(OptionalExamples* examples) {

	if(examples->part_one.present) {
		free_examples(examples->part_one.examples);
	}

	if(examples->part_two.present) {
		free_examples(examples->part_two.examples);
	}
}

static bool run_examples_impl(const DayStruct* const day, const size_t day_num, CliOptions options,
                              const Examples* examples, DayPart part) {
	for(size_t i = 0; i < TVEC_LENGTH(Example, examples->array); ++i) {
		const Example* example = TVEC_GET_AT(Example, &(examples->array), i);

		tstr input = tstr_null();

		if(example->type == SourceTypeString) {
			input = tstr_dup(&(example->value));

			if(tstr_len(&input) == 0) {
				tcolored_cio_fprintf(stderr,
				                     COLOR_RED
				                     "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED
				                     " at " COLOR_YELLOW "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED
				                     ":" COLOR_YELLOW " Example " COLOR_PURPLE "(" SIZE_T_FMT
				                     ")" COLOR_YELLOW " string input is empty\n" COLOR_RESET,
				                     day_num, part_to_human_readable(part), i);

				return false;
			}
		} else if(example) {

			tstr abs_file_path = get_abs_file_path(
			    day_num, tstr_static_from_static_cstr(tstr_cstr(&(example->value))));

			if(tstr_is_null(&abs_file_path)) {
				tcolored_cio_fprintf(
				    stderr,
				    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
				              "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
				              " Couldn't resolve example" COLOR_PURPLE "(" SIZE_T_FMT
				              ")" COLOR_YELLOW " path for: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW
				              "'\n" COLOR_RESET,
				    day_num, part_to_human_readable(part), i, TSTR_FMT_ARGS(example->value));

				return false;
			}

			input = tstr_read_file(tstr_cstr(&abs_file_path));

			if(tstr_is_null(&input)) {
				tcolored_cio_fprintf(
				    stderr,
				    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
				              "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
				              " Example " COLOR_PURPLE "(" SIZE_T_FMT ")" COLOR_YELLOW
				              " File not found: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW
				              "'\n" COLOR_RESET,
				    day_num, part_to_human_readable(part), i, TSTR_FMT_ARGS(abs_file_path));

				tstr_free(&abs_file_path);
				return false;
			}

			if(tstr_len(&input) == 0) {
				tcolored_cio_fprintf(
				    stderr,
				    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
				              "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
				              " Example " COLOR_PURPLE "(" SIZE_T_FMT ")" COLOR_YELLOW
				              " File is empty: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW
				              "'\n" COLOR_RESET,
				    day_num, part_to_human_readable(part), i, TSTR_FMT_ARGS(abs_file_path));

				tstr_free(&abs_file_path);
				return false;
			}

			tstr_free(&abs_file_path);

		} else {
			ABORT_WITH_MESSAGE("invalid type");
		}

		flush_io();

		DayResult result = day->solve_fn(&input, true, part);

		flush_io();

		tstr_free(&input);

		if(!day_result_eq(&result, &(example->expected))) {
			tcolored_cio_fprintf(
			    stderr,
			    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
			              "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
			              " Example " COLOR_PURPLE "(" SIZE_T_FMT ")" COLOR_YELLOW
			              " result is not equal: expected " COLOR_GREEN DAY_RESULT_FMT COLOR_YELLOW
			              " but got " COLOR_RED DAY_RESULT_FMT COLOR_YELLOW "\n" COLOR_RESET,
			    day_num, part_to_human_readable(part), i,
			    USE_CUSTOM_FORMATTER(DayResult, example->expected),
			    USE_CUSTOM_FORMATTER(DayResult, result));

			free_day_result(&result);
			return false;
		}

		if(options.verbose) {
			tcolored_cio_fprintf(
			    stdout,
			    COLOR_WHITE "[VERBOSE] " COLOR_CYAN "Example " COLOR_PURPLE "(" SIZE_T_FMT
			                ")" COLOR_CYAN " result for day " COLOR_PURPLE SIZE_T_FMT COLOR_CYAN
			                " at " COLOR_YELLOW "part" COLOR_PURPLE " " SIZE_T_FMT COLOR_CYAN
			                ": " COLOR_GREEN DAY_RESULT_FMT "\n" COLOR_RESET,
			    i, day_num, part_to_human_readable(part), USE_CUSTOM_FORMATTER(DayResult, result));
		}

		free_day_result(&result);
	}

	return true;
}

bool run_day(const DayStruct* const day, const size_t day_num, CliOptions options) {

	if(day->solve_fn == NULL) {
		tcolored_cio_fprintf(
		    stderr, COLOR_RED "Day is undefined:" COLOR_YELLOW " " SIZE_T_FMT "\n" COLOR_RESET,
		    day_num);
		return false;
	}

	OptionalExamples examples = get_optional_examples(day_num);

#define FREE_AT_END() \
	do { \
		free_optional_examples(&examples); \
	} while(false)

	if(options.parts == AllParts || options.parts == OnlyPart1) {

		if(!run_example_impl(day, day_num, options, DayPart1)) {
			FREE_AT_END();
			return false;
		}

		if(examples.part_one.present) {
			if(!run_examples_impl(day, day_num, options, examples.part_one.examples, DayPart1)) {
				FREE_AT_END();
				return false;
			}
		}

		if(!run_part_impl(day, day_num, options, DayPart1)) {
			FREE_AT_END();
			return false;
		}
	}

	if(options.parts == AllParts || options.parts == OnlyPart2) {

		if(!run_example_impl(day, day_num, options, DayPart2)) {
			FREE_AT_END();
			return false;
		}

		if(examples.part_two.present) {
			if(!run_examples_impl(day, day_num, options, examples.part_two.examples, DayPart2)) {
				FREE_AT_END();
				return false;
			}
		}

		if(!run_part_impl(day, day_num, options, DayPart2)) {
			FREE_AT_END();
			return false;
		}
	}

	FREE_AT_END();
	return true;
}

#undef FREE_AT_END

bool day_result_eq(const DayResult* result1, const DayResult* result2) {
	if(result1 == NULL || result2 == NULL) {
		return false;
	}

	if(result1->type != result2->type) {
		return false;
	}

	switch(result1->type) {
		case DayResultTypeNumber: {
			const DayResultNumber* number1 = &(result1->data.number);
			const DayResultNumber* number2 = &(result2->data.number);

			return *number1 == *number2;
		}
		case DayResultTypeString: {
			const tstr* string1 = &(result1->data.string);
			const tstr* string2 = &(result2->data.string);

			return tstr_eq(string1, string2);
		}
		default: {
			return false;
		}
	}
}

void free_day_result(DayResult* result) {
	switch(result->type) {
		case DayResultTypeNumber: {
			// noop
			break;
		}
		case DayResultTypeString: {
			tstr* string = &(result->data.string);

			tstr_free(string);
			break;
		}
		default: {
			break;
		}
	}
}

IMPLEMENT_COLOR_CUSTOM_FORMATTER(DayResult, day_result) {
	switch(day_result->type) {
		case DayResultTypeNumber: {
			const DayResultNumber* number = &(day_result->data.number);

			tstr result = tstr_from("");

			TStrResult res = tstr_fmt(&result, DAY_RESULT_NUMBER_FMT, *number);

			if(res != TStrResultOk) {
				return tstr_null();
			}

			return result;
		}
		case DayResultTypeString: {
			const tstr* string = &(day_result->data.string);

			tstr result = tstr_from("");

			TStrResult res = tstr_fmt(&result, "'" TSTR_FMT "'", TSTR_FMT_ARGS(*string));

			if(res != TStrResultOk) {
				return tstr_null();
			}

			return result;
		}
		default: {
			return tstr_null();
		}
	}
}
