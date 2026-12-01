
#include "./helpers/base.h"
#include <stdio.h>

// temporary
DayResult solve_day01(const tstr* input, const bool is_example, const uint8_t part);

int main(const int argc, char const* argv[]) {

	{
		tstr example_1_content = tstr_read_file("src/day 01/example.txt");

		if(tstr_is_null(&example_1_content)) {
			fprintf(stderr, "ERROR: no such file\n");
			return 1;
		}

		DayResult result = solve_day01(&example_1_content, true, 0);

		tstr_free(&example_1_content);

		fprintf(stderr, "RES: %ld\n", result);
	}

	{
		tstr solve_1_content = tstr_read_file("src/day 01/input.txt");

		if(tstr_is_null(&solve_1_content)) {
			fprintf(stderr, "ERROR: no such file\n");
			return 1;
		}

		DayResult result2 = solve_day01(&solve_1_content, false, 0);

		tstr_free(&solve_1_content);

		fprintf(stderr, "RES: %ld\n", result2);
	}

	{
		tstr example_1_content = tstr_read_file("src/day 01/example.txt");

		if(tstr_is_null(&example_1_content)) {
			fprintf(stderr, "ERROR: no such file\n");
			return 1;
		}

		DayResult result = solve_day01(&example_1_content, true, 1);

		tstr_free(&example_1_content);

		fprintf(stderr, "RES: %ld\n", result);
	}

	{
		tstr solve_1_content = tstr_read_file("src/day 01/input.txt");

		if(tstr_is_null(&solve_1_content)) {
			fprintf(stderr, "ERROR: no such file\n");
			return 1;
		}

		DayResult result2 = solve_day01(&solve_1_content, false, 1);

		tstr_free(&solve_1_content);

		fprintf(stderr, "RES: %ld\n", result2);
	}

	UNUSED(argc);
	UNUSED(argv);
	fprintf(stderr, "TODO\n");
	return 1;
}
