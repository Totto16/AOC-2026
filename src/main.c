
#include "./helpers/base.h"
#include <stdio.h>

// temporary
DayResult solve_day01(const tstr* input, const bool is_example);

int main(const int argc, char const* argv[]) {

	tstr example_1_content = tstr_read_file("src/day 01/example_1.txt");

	if(tstr_is_null(&example_1_content)) {
		fprintf(stderr, "ERROR: no such file\n");
		return 1;
	}

	DayResult result = solve_day01(&example_1_content, true);

	tstr_free(&example_1_content);

	fprintf(stderr, "RES: %ld\n", result);

	UNUSED(argc);
	UNUSED(argv);
	fprintf(stderr, "TODO\n");
	return 1;
}
