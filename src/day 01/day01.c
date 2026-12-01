#include "helpers/base.h"

#include <tmap.h>
#include <tvec.h>

#define ERROR_TODO(exit_code) \
	do { \
		fprintf(stderr, "ERROR\n"); \
		exit(exit_code); \
	} while(false)

typedef uint64_t IDType;

TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(IDType, id_type, size_t, IDMapImpl)

TMAP_HASH_FUNC_SIG(IDType, id_type) {
	return TMAP_HASH_SCALAR(key);
}

TMAP_EQ_FUNC_SIG(IDType, id_type) {
	return key1 == key2;
}

typedef TMAP_TYPENAME_MAP(IDMapImpl) IDMap;

DayResult solve_day01(const tstr* input, const bool is_example) {

	UNUSED(is_example);

	IDMap map = TMAP_EMPTY(IDMapImpl);

	tstr_split_iter iter = tstr_split_init(tstr_as_view(input), "\n");

	while(true) {
		tstr_view part;

		bool split_succeeded = tstr_split_next(&iter, &part);

		if(!split_succeeded) {
			break;
		}

		int result = 0;
		// TODO: support larger numbers
		bool ok = tstr_view_to_int(part, &result);

		if(!ok) {
			ERROR_TODO(1);
		}

		IDType id_type = result;

		TmapInsertResult insert_result = TMAP_INSERT(IDMapImpl, &map, id_type, (size_t)1UL, false);

		if(insert_result == TmapInsertResultOk) {
			// do nothing
		} else if(insert_result == TmapInsertResultWouldOverwrite) {
			size_t* entry = TMAP_GET_MUT(IDMapImpl, &map, id_type);

			*entry = *entry + 1;

		} else {
			ERROR_TODO(1);
		}

		// TODO
	}

	DayResult result = 1;

	return result;
}

const DayStruct day01 = {
    .input = TSTR_STATIC_LIT("input.txt"),
    .examples =
        (DayExamples){
            .type = ExamplesTypeSeparate,
            .first = (DayExample){.expected = 186276, .file = TSTR_STATIC_LIT("example_1.txt")},
            .second = (DayExample){.expected = -1, .file = TSTR_STATIC_LIT("example_2.txt")},
        },
    .solve_fn = solve_day01,
};

REGISTER_AOC_DAY(1, day01)
