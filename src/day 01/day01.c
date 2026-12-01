#include "helpers/base.h"

#include <tmap.h>
#include <tvec.h>

#define ERROR_TODO(msg, exit_code) \
	do { \
		fprintf(stderr, "ERROR:" msg "\n"); \
		exit(exit_code); \
	} while(false)

typedef struct {
	uint64_t id;
} IDType;

TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(IDType, id_type, size_t, IDMapImpl)

TMAP_HASH_FUNC_SIG(IDType, id_type) {
	return TMAP_HASH_SCALAR(key.id);
}

TMAP_EQ_FUNC_SIG(IDType, id_type) {
	return key1.id == key2.id;
}

typedef TMAP_TYPENAME_MAP(IDMapImpl) IDMap;

#define USE_TOP_AMOUNT 3

static void insert_if_bigger(IDType (*const max_ids)[USE_TOP_AMOUNT],
                             size_t (*const max_id_values)[USE_TOP_AMOUNT], IDType id,
                             size_t amount, size_t start) {

	for(size_t i = start; i < USE_TOP_AMOUNT; ++i) {
		if((*max_id_values)[i] < amount) {
			IDType old_id = (*max_ids)[i];
			(*max_ids)[i] = id;

			size_t old_max = (*max_id_values)[i];
			(*max_id_values)[i] = amount;
			insert_if_bigger(max_ids, max_id_values, old_id, old_max, i + 1);
			break;
		}
	}
}

static void insert_if_smaller(IDType (*const min_ids)[USE_TOP_AMOUNT],
                              size_t (*const min_id_values)[USE_TOP_AMOUNT], IDType id,
                              size_t amount, size_t start) {

	for(size_t i = start; i < USE_TOP_AMOUNT; ++i) {
		if((*min_id_values)[i] > amount) {
			IDType old_id = (*min_ids)[i];
			(*min_ids)[i] = id;

			size_t old_min = (*min_id_values)[i];
			(*min_id_values)[i] = amount;
			insert_if_smaller(min_ids, min_id_values, old_id, old_min, i + 1);
			break;
		}
	}
}

DayResult solve_day01(const tstr* input, const bool is_example, const uint8_t part) {

	UNUSED(is_example);

	IDMap map = TMAP_EMPTY(IDMapImpl);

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

		int result = 0;
		// TODO: support larger numbers
		bool ok = tstr_view_to_int(part, &result);

		if(!ok) {
			ERROR_TODO("can't get int from view", 1);
		}

		IDType id_type = {.id = result};

		TmapInsertResult insert_result = TMAP_INSERT(IDMapImpl, &map, id_type, (size_t)1UL, false);

		if(insert_result == TmapInsertResultOk) {
			// do nothing
		} else if(insert_result == TmapInsertResultWouldOverwrite) {
			size_t* entry = TMAP_GET_MUT(IDMapImpl, &map, id_type);

			*entry = *entry + 1;

		} else {
			ERROR_TODO("invalid insert", 1);
		}
	}

	// don't use sort, as we just use nee the top 3 entries, so that is O(USE_TOP_AMOUNT*n) which is
	// better then most sorting algorithms if USE_TOP_AMOUNT is small (note the O() notation is
	// wrong, as it is O(USE_TOP_AMOUNT! * n)) as we do 3*2*1 potential checks (so factorial)

	if(TMAP_SIZE(IDMapImpl, &map) < USE_TOP_AMOUNT) {
		ERROR_TODO("not enough entries to get the best X", 1);
	}

	if(part == 0) {

		IDType max_ids[USE_TOP_AMOUNT];
		for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
			max_ids[i] = (IDType){.id = 0};
		}
		size_t max_id_values[USE_TOP_AMOUNT];
		for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
			max_id_values[i] = 0;
		}

		TMAP_TYPENAME_ITER(IDMapImpl)
		iter = TMAP_ITER_INIT(IDMapImpl, &map);

		TMAP_TYPENAME_ENTRY(IDMapImpl) value;

		while(TMAP_ITER_NEXT(IDMapImpl, &iter, &value)) {

			insert_if_bigger(&max_ids, &max_id_values, value.key, value.value, 0);
		}

		DayResult result = 1;
		for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
			result = result * (DayResult)max_ids[i].id;
		}

		return result;

	} else if(part == 1) {
		IDType min_ids[USE_TOP_AMOUNT];
		for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
			min_ids[i] = (IDType){.id = UINT64_MAX};
		}
		size_t max_id_values[USE_TOP_AMOUNT];
		for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
			max_id_values[i] = SIZE_MAX;
		}

		TMAP_TYPENAME_ITER(IDMapImpl)
		iter = TMAP_ITER_INIT(IDMapImpl, &map);

		TMAP_TYPENAME_ENTRY(IDMapImpl) value;

		while(TMAP_ITER_NEXT(IDMapImpl, &iter, &value)) {

			insert_if_smaller(&min_ids, &max_id_values, value.key, value.value, 0);
		}

		DayResult result = 1;
		for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
			result = result * (DayResult)min_ids[i].id;
		}

		return result;
	} else {
		return -1;
	}
}

const DayStruct day01 = {
    .input = TSTR_STATIC_LIT("input.txt"),
    .examples =
        (DayExamples){
            .type = ExamplesTypeSingle,
            .first = (DayExample){.expected = 186276, .file = TSTR_STATIC_LIT("example.txt")},
            .second = (DayExample){.expected = -1, .file = TSTR_STATIC_LIT("")},
        },
    .solve_fn = solve_day01,
};

REGISTER_AOC_DAY(1, day01)
