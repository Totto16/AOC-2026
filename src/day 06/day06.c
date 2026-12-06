#include "helpers/base.h"

#include <tmap.h>
#include <tvec.h>

typedef struct {
	uint64_t value;
} Light;

typedef struct {
	bool _unused;
} Monostate;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Light, light, Monostate, LightSetImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

typedef TMAP_TYPENAME_MAP(LightSetImpl) LightSet;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Light, light, LightSet, LightMapImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_HASH_FUNC_SIG(Light, light) {
	return TMAP_HASH_SCALAR(key.value);
}

TMAP_EQ_FUNC_SIG(Light, light) {
	return key1.value == key2.value;
}

typedef TMAP_TYPENAME_MAP(LightMapImpl) LightMap;

static void insert_light_into_array(LightMap* map, Light light1, Light light2) {

	LightSet new_set = TMAP_EMPTY(LightSetImpl);

	TmapInsertResult insert_result = TMAP_INSERT(LightMapImpl, map, light1, new_set, false);

	if(insert_result == TmapInsertResultOk) {
		// do nothing
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// noop, we just get the array later
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}

	LightSet* entry = TMAP_GET_MUT(LightMapImpl, map, light1);

	insert_result = TMAP_INSERT(LightSetImpl, entry, light2, (Monostate){}, false);

	if(insert_result == TmapInsertResultOk) {
		// noop
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// noop
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}
}

static void add_light_pair(LightMap* map, Light light1, Light light2) {

	insert_light_into_array(map, light1, light2);
	insert_light_into_array(map, light2, light1);
}

typedef struct {
	Light value;
	uint64_t size;
	bool found;
} Middle;

static DayResult solve_day06(const tstr* input, const bool is_example, const DayPart part) {

	LightMap map = TMAP_EMPTY(LightMapImpl);

	tstr_split_iter split_iter_newline = tstr_split_init(tstr_as_view(input), "\n");

	while(true) {
		tstr_view line;

		bool split_succeeded = tstr_split_next(&split_iter_newline, &line);

		if(!split_succeeded) {
			break;
		}

		if(line.len == 0) {
			continue;
		}

		tstr_split_result split_res = tstr_split(line, "-");

		if(!split_res.ok) {
			ABORT_WITH_MESSAGE("invalid input");
		}

		uint64_t first_num = 0;
		bool res_ok = tstr_view_to_uint64_t(split_res.first, &first_num);

		if(!res_ok) {
			ABORT_WITH_MESSAGE("number parse error");
		}

		tstr_view next_numbers = split_res.second;

		tstr_split_iter split_iter_comma = tstr_split_init(next_numbers, ",");

		while(true) {
			tstr_view number2;

			bool split_succeeded = tstr_split_next(&split_iter_comma, &number2);

			if(!split_succeeded) {
				break;
			}

			if(number2.len == 0) {
				continue;
			}

			uint64_t second_num = 0;
			bool res_ok = tstr_view_to_uint64_t(number2, &second_num);

			if(!res_ok) {
				ABORT_WITH_MESSAGE("number parse error");
			}

			add_light_pair(&map, (Light){.value = first_num}, (Light){.value = second_num});
		}
	}

	Middle middle = {.found = false, .size = 0, .value = (Light){.value = 0}};

	TMAP_TYPENAME_ITER(LightMapImpl)
	iter = TMAP_ITER_INIT(LightMapImpl, &map);

	TMAP_TYPENAME_ENTRY(LightMapImpl) value;

	while(TMAP_ITER_NEXT(LightMapImpl, &iter, &value)) {

		const size_t size = TMAP_SIZE(LightSetImpl, &(value.value));

		if(size > middle.size) {
			middle = (Middle){.found = true, .size = size, .value = value.key};
		}
	}

	if(!middle.found) {
		ABORT_WITH_MESSAGE("no middle found");
	}

	DayResult result = (DayResult)middle.value.value;

	UNUSED(is_example);
	UNUSED(part);

	return result;
}

static const DayStruct day06 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT_CONST("example_1.txt"),
            .second = TSTR_STATIC_LIT_CONST("example_2.txt"),
        },
    .solve_fn = solve_day06,
    .results = {.example =
                    {
                        .first = 6,
                        .second = -1,
                    },
                .real = {.first = {.has_result = false, .result = -1},
                         .second = {.has_result = false, .result = -1}}},
};

REGISTER_AOC_DAY(6, day06)
