
#include "./helpers/base.h"

#include <stdio.h>

int main(const int argc, char const* argv[]) {

	if(argc < 0) {
		tcolored_cio_fprintf(stderr, COLOR_RED "ARGC is negative:" COLOR_YELLOW " %d\n" COLOR_RESET,
		                     argc);
		return 1;
	}

	bool run_all_days = true;
	size_t day_to_run = 0;

	CliOptions options = {.strict = false, .verbose = false};

	bool parsed_positional = false;

	for(size_t i = 1; i < (size_t)argc; ++i) {
		tstr_view view = tstr_view_from(argv[i]);

		if(tstr_view_starts_with(view, "-")) {
			if(tstr_view_eq_view(view, TSTR_VIEW_LIT("-v"))) {
				options.verbose = true;
			} else if(tstr_view_eq_view(view, TSTR_VIEW_LIT("-s"))) {
				options.strict = true;
			} else if(tstr_view_eq_view(view, TSTR_VIEW_LIT("--verbose"))) {
				options.verbose = true;
			} else if(tstr_view_eq_view(view, TSTR_VIEW_LIT("--strict"))) {
				options.strict = true;
			} else {
				tcolored_cio_fprintf(
				    stderr, COLOR_RED "Unexpected option: " COLOR_YELLOW TSTR_FMT "\n" COLOR_RESET,
				    TSV_FMT_ARGS(view));
				return 1;
			}
		} else if(parsed_positional) {
			tcolored_cio_fprintf(
			    stderr, COLOR_RED "Unexpected argument: " COLOR_YELLOW TSTR_FMT "\n" COLOR_RESET,
			    TSV_FMT_ARGS(view));
			return 1;
		} else {

			uint64_t result = 0;
			bool res_ok = tstr_view_to_uint64_t(view, &result);

			if(!res_ok) {
				tcolored_cio_fprintf(stderr,
				                     COLOR_RED "Error in parsing number: " COLOR_YELLOW TSTR_FMT
				                               "\n" COLOR_RESET,
				                     TSV_FMT_ARGS(view));
				return 1;
			}

			if(result >= DAYS_IN_AOC) {
				tcolored_cio_fprintf(
				    stderr, COLOR_RED "Number to big: " COLOR_YELLOW UINT64_T_FMT "\n" COLOR_RESET,
				    result);
				return 1;
			}

			run_all_days = false;
			day_to_run = result;
			parsed_positional = true;
		}
	}

	if(run_all_days) {
		uint8_t result = 0;
		for(size_t i = 0; i < DAYS_IN_AOC; ++i) {
			if(can_run_day_by_number(i)) {

				bool res_ok = run_day_by_number(i, options);

				if(res_ok) {
					result++;
					if(result == 0) {
						result = 1;
					}
				}
			}
		}

		return result;
	}

	bool res_ok = run_day_by_number(day_to_run, options);

	if(!res_ok) {
		return 1;
	}

	return 0;
}
