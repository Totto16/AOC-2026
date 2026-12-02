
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

	for(size_t i = 1; i < (size_t)argc; ++i) {
		tstr_view view = tstr_view_from(argv[i]);

		if(i > 2) {
			tcolored_cio_fprintf(
			    stderr, COLOR_RED "Unexpected argument: " COLOR_YELLOW TSTR_FMT "\n" COLOR_RESET,
			    TSV_FMT_ARGS(view));
			return 1;
		}

		int result = 0;
		// TODO: use unsigned function in the first place
		bool ok = tstr_view_to_int(view, &result);

		if(!ok) {
			tcolored_cio_fprintf(stderr,
			                     COLOR_RED "Error in parsing number: " COLOR_YELLOW TSTR_FMT
			                               "\n" COLOR_RESET,
			                     TSV_FMT_ARGS(view));
			return 1;
		}

		if(result < 0) {
			tcolored_cio_fprintf(
			    stderr, COLOR_RED "Number is negative: " COLOR_YELLOW "%d\n" COLOR_RESET, result);
			return 1;
		}

		run_all_days = false;
		day_to_run = result;
	}

	if(run_all_days) {
		int result = 0;
		for(size_t i = 0; i < DAYS_IN_AOC; ++i) {
			if(can_run_day_by_number(i)) {

				bool ok = run_day_by_number(i);

				if(!ok) {
					result++;
					if(result == 0) {
						result = 1;
					}
				}
			}
		}

		return result;
	}

	bool ok = run_day_by_number(day_to_run);

	if(!ok) {
		return 1;
	}

	return 0;
}
