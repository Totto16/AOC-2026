#include "helpers/base.h"

#include <tmap.h>

typedef struct {
	uint64_t id;
} IDType;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(IDType, id_type, size_t, IDMapImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_HASH_FUNC_SIG(IDType, id_type) {
	return TMAP_HASH_SCALAR(key.id);
}

TMAP_EQ_FUNC_SIG(IDType, id_type) {
	return key1.id == key2.id;
}

typedef TMAP_TYPENAME_MAP(IDMapImpl) IDMap;

#define USE_TOP_AMOUNT 3

typedef struct {
	IDType id;
	size_t amount;
} SortState;

static void
insert_if_bigger(SortState (*const max_states)[USE_TOP_AMOUNT], // NOLINT(misc-no-recursion)
                 SortState state, size_t start) {

	for(size_t i = start; i < USE_TOP_AMOUNT; ++i) {
		if((*max_states)[i].amount < state.amount) {
			SortState old_state = (*max_states)[i];
			(*max_states)[i] = state;

			insert_if_bigger(max_states, old_state, i + 1);
			break;
		}
	}
}

static void
insert_if_smaller(SortState (*const min_states)[USE_TOP_AMOUNT], // NOLINT(misc-no-recursion)
                  SortState state, size_t start) {

	for(size_t i = start; i < USE_TOP_AMOUNT; ++i) {
		if((*min_states)[i].amount > state.amount) {
			SortState old_state = (*min_states)[i];
			(*min_states)[i] = state;

			insert_if_smaller(min_states, old_state, i + 1);
			break;
		}
	}
}

static void free_idmap(IDMap* map) {
	TMAP_FREE(IDMapImpl, map);
}

static DayResult solve_day01(const tstr* input, const bool is_example, const DayPart part) {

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

		uint64_t result = 0;
		bool res_ok = tstr_view_to_uint64_t(part, &result);

		if(!res_ok) {
			ABORT_WITH_MESSAGE("can't get int from view");
		}

		IDType id_type = {.id = result};

		TmapInsertResult insert_result = TMAP_INSERT(IDMapImpl, &map, id_type, (size_t)1UL, false);

		if(insert_result == TmapInsertResultOk) {
			// do nothing
		} else if(insert_result == TmapInsertResultWouldOverwrite) {
			size_t* entry = TMAP_GET_MUT(IDMapImpl, &map, id_type);

			*entry = *entry + 1;

		} else {
			ABORT_WITH_MESSAGE("invalid insert");
		}
	}

	// don't use sort, as we just use nee the top 3 entries, so that is O(USE_TOP_AMOUNT*n) which is
	// better then most sorting algorithms if USE_TOP_AMOUNT is small (note the O() notation is
	// wrong, as it is O(USE_TOP_AMOUNT! * n)) as we do 3*2*1 potential checks (so factorial)

	if(TMAP_SIZE(IDMapImpl, &map) < USE_TOP_AMOUNT) {
		ABORT_WITH_MESSAGE("not enough entries to get the best X");
	}

	if(part == DayPart1) {

		SortState max_states[USE_TOP_AMOUNT];
		for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
			max_states[i] = (SortState){.id = (IDType){.id = 0}, .amount = 0};
		}

		TMAP_TYPENAME_ITER(IDMapImpl)
		iter = TMAP_ITER_INIT(IDMapImpl, &map);

		TMAP_TYPENAME_ENTRY(IDMapImpl) value;

		while(TMAP_ITER_NEXT(IDMapImpl, &iter, &value)) {
			SortState state = {.id = value.key, .amount = value.value};
			insert_if_bigger(&max_states, state, 0);
		}

		uint64_t sum = 1;

		for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
			sum = sum * max_states[i].id.id;
		}

		free_idmap(&map);

		DayResult result = DAY_RESULT_NUMBER(sum);
		return result;
	}

	SortState min_states[USE_TOP_AMOUNT];
	for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
		min_states[i] = (SortState){.id = (IDType){.id = UINT64_MAX}, .amount = SIZE_MAX};
	}

	TMAP_TYPENAME_ITER(IDMapImpl)
	iter = TMAP_ITER_INIT(IDMapImpl, &map);

	TMAP_TYPENAME_ENTRY(IDMapImpl) value;

	while(TMAP_ITER_NEXT(IDMapImpl, &iter, &value)) {
		SortState state = {.id = value.key, .amount = value.value};
		insert_if_smaller(&min_states, state, 0);
	}

	uint64_t sum = 1;

	for(size_t i = 0; i < USE_TOP_AMOUNT; ++i) {
		sum = sum * min_states[i].id.id;
	}

	free_idmap(&map);

	DayResult result = DAY_RESULT_NUMBER(sum);

	return result;
}

static const DayStruct day01 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSingle,
            .first = TSTR_STATIC_LIT_CONST("example.txt"),
            .second = TSTR_STATIC_LIT_CONST(""),
        },
    .solve_fn = solve_day01,
    .results = {.example =
                    {
                        .first = DAY_RESULT_NUMBER_CONST(186276),
                        .second = DAY_RESULT_NUMBER_CONST(193050),
                    },
                .real = {.first = {.has_result = true, .result = DAY_RESULT_NUMBER_CONST(50516100)},
                         .second = {.has_result = true, .result = DAY_RESULT_NUMBER_CONST(65444400)}}},
};

REGISTER_AOC_DAY(1, day01)
