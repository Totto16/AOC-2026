#include "./base.h"

#include <stdint.h>
#include <unistd.h>

DayStruct g_days[DAYS_IN_AOC] = {0}; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

bool run_day_by_number(size_t num) {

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

	return run_day(day, num);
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

static bool run_example_impl(const DayStruct* const day, const size_t day_num, DayPart part) {

	tstr_static example_file =
	    (day->examples.type == InputTypeSeparate)
	        ? (part == DayPart1 // NOLINT(readability-avoid-nested-conditional-operator)
	               ? day->examples.first
	               : day->examples.second)
	        : day->examples.first;

	DayResult expected_result =
	    part == DayPart1 ? day->results.example.first : day->results.example.second;

	tstr abs_file_path = get_abs_file_path(day_num, example_file);

	if(tstr_is_null(&abs_file_path)) {
		tcolored_cio_fprintf(
		    stderr,
		    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
		              "example" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		              " Couldn't resolve path for: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW
		              "'\n" COLOR_RESET,
		    day_num, part_to_human_readable(part), TSTR_STATIC_FMT_ARGS(example_file));

		return false;
	}

	tstr example_content = tstr_read_file(tstr_cstr(&abs_file_path));

	if(tstr_is_null(&example_content)) {
		tcolored_cio_fprintf(
		    stderr,
		    COLOR_RED "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
		              "example" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		              " File not found: '" COLOR_CYAN TSTR_FMT COLOR_YELLOW "'\n" COLOR_RESET,
		    day_num, part_to_human_readable(part), TSTR_FMT_ARGS(abs_file_path));

		tstr_free(&abs_file_path);
		return false;
	}

	tstr_free(&abs_file_path);

	DayResult result = day->solve_fn(&example_content, true, part);

	tstr_free(&example_content);

	if(result != expected_result) {
		tcolored_cio_fprintf(
		    stderr,
		    COLOR_RED
		    "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW "example" COLOR_CYAN
		    " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
		    " Example result is not equal: expected " COLOR_GREEN DAY_RESULT_FMT COLOR_YELLOW
		    " but got " COLOR_RED DAY_RESULT_FMT COLOR_YELLOW "\n" COLOR_RESET,
		    day_num, part_to_human_readable(part), expected_result, result);
		return false;
	}

	return true;
}

static bool run_part_impl(const DayStruct* const day, const size_t day_num, DayPart part) {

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

	tstr_free(&abs_file_path);

	DayResult result = day->solve_fn(&content, false, part);

	tstr_free(&content);

	if(expected_result.has_result) {
		if(result != expected_result.result) {
			tcolored_cio_fprintf(
			    stderr,
			    COLOR_RED
			    "Error in day " COLOR_CYAN SIZE_T_FMT COLOR_RED " at " COLOR_YELLOW
			    "part" COLOR_CYAN " " SIZE_T_FMT COLOR_RED ":" COLOR_YELLOW
			    " Example result is not equal: expected " COLOR_GREEN DAY_RESULT_FMT COLOR_YELLOW
			    " but got " COLOR_RED DAY_RESULT_FMT COLOR_YELLOW "\n" COLOR_RESET,
			    day_num, part_to_human_readable(part), expected_result.result, result);
			return false;
		}
	}

	tcolored_cio_fprintf(stdout,
	                     COLOR_CYAN "Result for day " COLOR_PURPLE SIZE_T_FMT COLOR_CYAN
	                                " at " COLOR_YELLOW "part" COLOR_PURPLE
	                                " " SIZE_T_FMT COLOR_CYAN ": " COLOR_GREEN DAY_RESULT_FMT
	                                "\n" COLOR_RESET,
	                     day_num, part_to_human_readable(part), result);

	return true;
}

bool run_day(const DayStruct* const day, const size_t day_num) {

	if(day->solve_fn == NULL) {
		tcolored_cio_fprintf(
		    stderr, COLOR_RED "Day is undefined:" COLOR_YELLOW " " SIZE_T_FMT "\n" COLOR_RESET,
		    day_num);
		return false;
	}

	if(!run_example_impl(day, day_num, DayPart1)) {
		return false;
	}

	if(!run_part_impl(day, day_num, DayPart1)) {
		return false;
	}

	if(!run_example_impl(day, day_num, DayPart2)) {
		return false;
	}

	if(!run_part_impl(day, day_num, DayPart2)) {
		return false;
	}
	return true;
}
