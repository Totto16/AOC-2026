#include "helpers/base.h"

#include <tmap.h>
#include <tvec.h>

#include <math.h>

typedef struct {
	uint64_t value;
} Light;

#define INITIAL_LIGHT_VALUE (uint64_t)(UINT64_MAX)

#define INITIAL_LIGHT ((Light){.value = INITIAL_LIGHT_VALUE})

typedef struct {
	bool _unused;
} Monostate;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Light, light, Monostate, LightSetImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

typedef TMAP_TYPENAME_MAP(LightSetImpl) LightSet;

typedef uint64_t Distance;

#define INITIAL_DISTANCE (uint64_t)(UINT64_MAX)

// NOTE: I said edge in two different contexts, edge of the grid, and edge of the tree / graph, it's
// confusing,m sorry to whoever is reading this
typedef struct {
	LightSet edges;
	Distance distance;
} LightInfo;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Light, light, LightInfo, LightMapImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_HASH_FUNC_SIG(Light, light) {
	return TMAP_HASH_SCALAR(key.value);
}

TMAP_EQ_FUNC_SIG(Light, light) {
	return key1.value == key2.value;
}

typedef TMAP_TYPENAME_MAP(LightMapImpl) LightMap;

#define INITIAL_ARRAY_IDX (size_t)(SIZE_MAX)

typedef struct {
	LightSet edges;
	size_t array_idx;
} LightInfo2;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Light, light, LightInfo2, LightMap2Impl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

typedef TMAP_TYPENAME_MAP(LightMap2Impl) LightMap2;

static void insert_light_into_array(LightMap* map, Light light1, Light light2) {

	LightInfo new_info = {
	    .edges = TMAP_EMPTY(LightSetImpl),
	    .distance = INITIAL_DISTANCE,
	};

	TmapInsertResult insert_result = TMAP_INSERT(LightMapImpl, map, light1, new_info, false);

	if(insert_result == TmapInsertResultOk) {
		// do nothing
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// noop, we just get the array later
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}

	LightInfo* entry = TMAP_GET_MUT(LightMapImpl, map, light1);

	insert_result = TMAP_INSERT(LightSetImpl, &(entry->edges), light2, (Monostate){}, false);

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

static void insert_light_into_array2(LightMap2* map, Light light1, Light light2) {

	LightInfo2 new_info = {
	    .edges = TMAP_EMPTY(LightSetImpl),
	    .array_idx = INITIAL_ARRAY_IDX,
	};

	TmapInsertResult insert_result = TMAP_INSERT(LightMap2Impl, map, light1, new_info, false);

	if(insert_result == TmapInsertResultOk) {
		// do nothing
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// noop, we just get the array later
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}

	LightInfo2* entry = TMAP_GET_MUT(LightMap2Impl, map, light1);

	insert_result = TMAP_INSERT(LightSetImpl, &(entry->edges), light2, (Monostate){}, false);

	if(insert_result == TmapInsertResultOk) {
		// noop
	} else if(insert_result == TmapInsertResultWouldOverwrite) {
		// noop
	} else {
		ABORT_WITH_MESSAGE("invalid insert");
	}
}

static void add_light_pair2(LightMap2* map, Light light1, Light light2) {

	insert_light_into_array2(map, light1, light2);
	insert_light_into_array2(map, light2, light1);
}

typedef struct {
	LightInfo* info[4];
	uint8_t count;
} InfoAcc;

static void recursive_distance_determination_impl(LightMap* map, const LightInfo* parent,
                                                  Distance previous_distance) {

	const Distance new_distance = previous_distance + 1;

	TMAP_TYPENAME_ITER(LightSetImpl)
	iter = TMAP_ITER_INIT(LightSetImpl, &(parent->edges));

	TMAP_TYPENAME_ENTRY(LightSetImpl) value;

	while(TMAP_ITER_NEXT(LightSetImpl, &iter, &value)) {

		LightInfo* info = TMAP_GET_MUT(LightMapImpl, map, value.key);

		if(info == NULL) {
			ABORT_WITH_MESSAGE("invalid get of edge");
		}

		if(info->distance <= new_distance) {
			// no need to recurse into this node, as it already has a better or equal path
		} else {
			info->distance = new_distance;
			recursive_distance_determination_impl(map, info, new_distance);
		}
	}
}

typedef struct {
	Light light;
	LightInfo2* info;
} Node;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(Node)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */

typedef TVEC_TYPENAME(Node) NodesArray;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Node, node, Monostate, NodeSetImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(Node, node, Node, NodeMapImpl)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */

typedef TMAP_TYPENAME_MAP(NodeMapImpl) NodeMap;

TMAP_HASH_FUNC_SIG(Node, node) {
	return TMAP_HASH_SCALAR(key.light.value);
}

TMAP_EQ_FUNC_SIG(Node, node) {
	return key1.light.value == key2.light.value;
}

typedef TMAP_TYPENAME_MAP(NodeSetImpl) NodeSet;

static LightInfo2* find_adjacent_edge(LightMap2* map, Light* lights_array, Node parent,
                                      const size_t array_size) {

	// this is a BFS (breath first search)

	// set it to the the top right, so that the recursive algorithm can set the found
	// values more easily, without needing to know the size
	lights_array[array_size - 1] = parent.light;
	parent.info->array_idx = array_size - 1;

	NodesArray queue = TVEC_EMPTY(Node);
	size_t head = 0;

	{
		TvecResult push_res = TVEC_PUSH(Node, &queue, parent);

		if(push_res != TvecResultOk) {
			ABORT_WITH_MESSAGE("array push OOM");
		}
	}

	NodeSet visited = TMAP_EMPTY(NodeSetImpl);

	{
		TmapInsertResult insert_result =
		    TMAP_INSERT(NodeSetImpl, &visited, parent, (Monostate){}, false);

		if(insert_result != TmapInsertResultOk) {
			ABORT_WITH_MESSAGE("invalid insert");
		}
	}

	NodeMap came_from = TMAP_EMPTY(NodeMapImpl);

	while(head < TVEC_LENGTH(Node, queue)) {

		const Node current = TVEC_AT(Node, queue, head);
		++head;

		fprintf(stderr, "processing node: %zu\n", current.light.value);

		const size_t size = TMAP_SIZE(LightSetImpl, &(current.info->edges));

		if(size == 2 && current.light.value != parent.light.value) {
			size_t i = 0;

			// we found the edge, set the info and array positions
			lights_array[i] = current.light;
			current.info->array_idx = i;
			++i;

			Node node = current;

			while(true) {

				Node* came_entry = TMAP_GET_MUT(NodeMapImpl, &came_from, node);

				if(came_entry == NULL) {
					break;
				}

				lights_array[i] = came_entry->light;
				came_entry->info->array_idx = i;

				node = *came_entry;
				++i;
			}

			if(i != array_size) {
				fprintf(stderr, "i: %zu\n", i);
				ABORT_WITH_MESSAGE("invalid path to edge");
			}

			return current.info;
		}

		TMAP_TYPENAME_ITER(LightSetImpl)
		iter = TMAP_ITER_INIT(LightSetImpl, &(current.info->edges));

		TMAP_TYPENAME_ENTRY(LightSetImpl) value;

		while(TMAP_ITER_NEXT(LightSetImpl, &iter, &value)) {

			LightInfo2* child_info = TMAP_GET_MUT(LightMap2Impl, map, value.key);

			if(child_info == NULL) {
				ABORT_WITH_MESSAGE("invalid get of edge");
			}
			const Node child = {.info = child_info, .light = value.key};

			const Monostate* visited_entry = TMAP_GET(NodeSetImpl, &visited, child);

			if(visited_entry != NULL) {
				continue;
			}

			TmapInsertResult insert_result =
			    TMAP_INSERT(NodeSetImpl, &visited, child, (Monostate){}, false);

			if(insert_result != TmapInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			insert_result = TMAP_INSERT(NodeMapImpl, &came_from, child, current, false);

			if(insert_result != TmapInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			TvecResult push_res = TVEC_PUSH(Node, &queue, child);

			if(push_res != TvecResultOk) {
				ABORT_WITH_MESSAGE("array push OOM");
			}
		}
	}

	return NULL;
}

static void determine_distance(LightMap* map) {

	size_t edge_count = 0;

	{

		TMAP_TYPENAME_ITER(LightMapImpl)
		iter = TMAP_ITER_INIT(LightMapImpl, map);

		TMAP_TYPENAME_ENTRY(LightMapImpl) value;

		while(TMAP_ITER_NEXT(LightMapImpl, &iter, &value)) {

			const size_t size = TMAP_SIZE(LightSetImpl, &(value.value.edges));

			if(size == 2) {
				// start with all edges
				LightInfo* edge = TMAP_GET_MUT(LightMapImpl, map, value.key);
				edge->distance = 0;
				recursive_distance_determination_impl(map, edge, 0);
				++edge_count;
			}
		}
	}

	if(edge_count != 4) {
		ABORT_WITH_MESSAGE("couldn't find all edges");
	}
}

typedef struct {
	Light value;
	Distance distance;
	bool found;
} Middle;

static DayResult solve_part1(const tstr* input) {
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

	determine_distance(&map);

	Middle middle = {.found = false, .distance = 0, .value = (Light){.value = 0}};

	TMAP_TYPENAME_ITER(LightMapImpl)
	iter = TMAP_ITER_INIT(LightMapImpl, &map);

	TMAP_TYPENAME_ENTRY(LightMapImpl) value;

	while(TMAP_ITER_NEXT(LightMapImpl, &iter, &value)) {

		if(value.value.distance == INITIAL_DISTANCE) {
			ABORT_WITH_MESSAGE("missing distance for node");
		}

		if(value.value.distance > middle.distance) {
			middle = (Middle){.found = true, .distance = value.value.distance, .value = value.key};
		}
	}

	if(!middle.found) {
		ABORT_WITH_MESSAGE("no middle found");
	}

	DayResult result = DAY_RESULT_NUMBER(middle.value.value);

	return result;
}

typedef struct {
	size_t x;
	size_t y;
} Coordinate;

#define INITIAL_COORDINATE_POS (size_t)(SIZE_MAX)

#define INITIAL_COORDINATE \
	((Coordinate){ \
	    .x = INITIAL_COORDINATE_POS, \
	    .y = INITIAL_COORDINATE_POS, \
	})

#define ID_POSITIONS_SIZE 3

typedef struct {
	Coordinate coordinates[ID_POSITIONS_SIZE];
} IdPositions;

typedef struct {
	Light light;
	LightInfo2* info;
} TempEdge;

static bool helper_is_correct_edge(LightMap2* map, const TempEdge* edge) {

	const LightInfo2* info = TMAP_GET(LightMap2Impl, map, edge->light);

	if(info == NULL) {
		ABORT_WITH_MESSAGE("invalid get of edge");
	}

	size_t unknown_edges = 0;

	TMAP_TYPENAME_ITER(LightSetImpl)
	iter = TMAP_ITER_INIT(LightSetImpl, &(info->edges));

	TMAP_TYPENAME_ENTRY(LightSetImpl) value;

	while(TMAP_ITER_NEXT(LightSetImpl, &iter, &value)) {

		LightInfo2* edge_info = TMAP_GET_MUT(LightMap2Impl, map, value.key);

		if(edge_info == NULL) {
			ABORT_WITH_MESSAGE("invalid get of edge");
		}

		//  don't set already set ones
		if(edge_info->array_idx == INITIAL_ARRAY_IDX) {
			unknown_edges++;
		}
	}

	return unknown_edges == 1;
}

typedef enum : uint8_t {
	MappedInfoFalse = 0,
	MappedInfoTrue = 1,

	MappedInfoUnknown = 0xFF,
} MappedInfo;

static MappedInfo get_flipped_info(size_t o1, size_t o2, size_t n1, size_t n2) {

	if(o1 > o2) {
		if(n1 > n2) {
			return MappedInfoFalse;
		} else if(n1 == n2) {
			ABORT_WITH_MESSAGE("implementation error: same point in flip calculation");
		}
		return MappedInfoTrue;
	} else if(o1 == o2) {
		ABORT_WITH_MESSAGE("implementation error: same point in flip calculation");
	} else {
		if(n1 > n2) {
			return MappedInfoTrue;
		} else if(n1 == n2) {
			ABORT_WITH_MESSAGE("implementation error: same point in flip calculation");
		}
		return MappedInfoFalse;
	}
}

static Coordinate determine_coordinates(LightMap2* map, const IdPositions* positions,
                                        Light id_for_coordinates) {

	// we can align the grid semi-correctly without any known positions just based on edges, we
	// search the fastest path from one edge to the next and then we rotate the grid if the
	// positions don't match

	// we allocate a 2d array for the temp grid (wrong orientation, but directions for each node
	// + edge is correct)

	const size_t map_size = TMAP_SIZE(LightMap2Impl, map);

	const size_t array_size = sqrt(map_size);

	fprintf(stderr, "array size: %zu\n", array_size);

	if(array_size * array_size != map_size) {
		ABORT_WITH_MESSAGE("not a grid");
	}

	Light* lights_array = malloc(sizeof(Light) * array_size * array_size);

	// could us memset for speed, but maybe the optimizer catches that?
	for(size_t i = 0; i < array_size; ++i) {
		for(size_t j = 0; j < array_size; ++j) {
			lights_array[(i * array_size) + j] = INITIAL_LIGHT;
		}
	}

	{
		// find one edge and then one of the adjacent ones

		TMAP_TYPENAME_ITER(LightMap2Impl)
		iter = TMAP_ITER_INIT(LightMap2Impl, map);

		TMAP_TYPENAME_ENTRY(LightMap2Impl) value;

		while(TMAP_ITER_NEXT(LightMap2Impl, &iter, &value)) {

			const size_t size = TMAP_SIZE(LightSetImpl, &(value.value.edges));

			if(size == 2) {
				// got an edge
				LightInfo2* edge = TMAP_GET_MUT(LightMap2Impl, map, value.key);

				Node edge_node = {.light = value.key, .info = edge};

				LightInfo2* edge2 = find_adjacent_edge(map, lights_array, edge_node, array_size);

				if(edge2 == NULL) {
					ABORT_WITH_MESSAGE("couldn't find edge");
				}

				break;
			}
		}
	}

	for(size_t i = 0; i < array_size; ++i) {
		for(size_t j = 0; j < array_size; ++j) {

			const Light* old_edge = &(lights_array[((i)*array_size) + j]);
			fprintf(stderr, "array: %zu %zu: %zu\n", i, j, old_edge->value);

			if(old_edge->value != INITIAL_LIGHT_VALUE) {
				const LightInfo2* old_info = TMAP_GET(LightMap2Impl, map, *old_edge);

				if(old_info == NULL) {
					ABORT_WITH_MESSAGE("invalid get of edge");
				}

				fprintf(stderr, "array idx: %zu\n", old_info->array_idx);
			}
		}
	}

	// now we have one full row, so we iterate every entry in that row and set the not set
	// neighbors yet
	for(size_t i = 1; i < array_size; ++i) {
		for(size_t j = 0; j < array_size; ++j) {

			const Light* old_edge = &(lights_array[((i - 1) * array_size) + j]);
			Light* new_edge = &(lights_array[(i * array_size) + j]);

			const LightInfo2* old_info = TMAP_GET(LightMap2Impl, map, *old_edge);

			if(old_info == NULL) {
				ABORT_WITH_MESSAGE("invalid get of edge");
			}

			TempEdge edges[2] = {};
			size_t edges_count = 0;

			TMAP_TYPENAME_ITER(LightSetImpl)
			iter = TMAP_ITER_INIT(LightSetImpl, &(old_info->edges));

			TMAP_TYPENAME_ENTRY(LightSetImpl) value;

			while(TMAP_ITER_NEXT(LightSetImpl, &iter, &value)) {

				LightInfo2* edge_info = TMAP_GET_MUT(LightMap2Impl, map, value.key);

				if(edge_info == NULL) {
					ABORT_WITH_MESSAGE("invalid get of edge");
				}

				//  don't set already set ones
				if(edge_info->array_idx != INITIAL_ARRAY_IDX) {
					continue;
				}

				if(edges_count >= 2) {
					ABORT_WITH_MESSAGE("no more than 2 edges should be unset per array index");
				}

				edges[edges_count] = (TempEdge){.info = edge_info, .light = value.key};
				edges_count++;
			}

			if(edges_count == 0) {
				ABORT_WITH_MESSAGE("at least one edge should be unset per array index");
			} else if(edges_count == 1) {
				// only one edge, so this is the correct one
				*new_edge = edges[0].light;
				edges[0].info->array_idx = (i * array_size) + j;
			} else {

				if(edges_count != 2) {
					ABORT_WITH_MESSAGE("implementation error");
				}
				// check which edge is the correct one

				bool first_correct = helper_is_correct_edge(map, &(edges[0]));

				bool second_correct = helper_is_correct_edge(map, &(edges[1]));

				if(first_correct == second_correct) {
					ABORT_WITH_MESSAGE("implementation error");
				}

				if(first_correct) {
					*new_edge = edges[0].light;
					edges[0].info->array_idx = (i * array_size) + j;
				} else {
					*new_edge = edges[1].light;
					edges[1].info->array_idx = (i * array_size) + j;
				}
			}
		}
	}

	// determine the states for this grid, is it flipped? is it rotated?

	const Light light_positions[ID_POSITIONS_SIZE] = {(Light){.value = 1}, (Light){.value = 2},
	                                                  (Light){.value = 3}};

	Coordinate mapped_coordinate[ID_POSITIONS_SIZE] = {};

	for(size_t i = 0; i < ID_POSITIONS_SIZE; ++i) {

		LightInfo2* info = TMAP_GET_MUT(LightMap2Impl, map, light_positions[i]);

		if(info == NULL) {
			ABORT_WITH_MESSAGE("invalid get of edge");
		}

		if(info->array_idx == INITIAL_ARRAY_IDX) {
			ABORT_WITH_MESSAGE("implementation error");
		}

		mapped_coordinate[i] =
		    (Coordinate){.x = info->array_idx % array_size, .y = info->array_idx / array_size};
	}

	for(size_t i = 0; i < array_size; ++i) {
		for(size_t j = 0; j < array_size; ++j) {

			const Light* old_edge = &(lights_array[((i)*array_size) + j]);
			fprintf(stderr, "array: %zu %zu: %zu\n", i, j, old_edge->value);
		}
	}

#define UPDATE_ROTATION(new) \
	do { \
		if(info_rotated == MappedInfoUnknown) { \
			info_rotated = (new); \
		} else if(info_rotated == (new)) { \
			/* noop*/ \
		} else { \
			ABORT_WITH_MESSAGE("implementation error: rotation: two points say something else"); \
		} \
	} while(false)

#define UPDATE_FLIP(new) \
	do { \
		if(info_flip == MappedInfoUnknown) { \
			info_flip = (new); \
		} else if(info_flip == (new)) { \
			/* noop*/ \
		} else { \
			ABORT_WITH_MESSAGE("implementation error: flip: two points say something else"); \
		} \
	} while(false)

	MappedInfo info_rotated = MappedInfoUnknown;
	MappedInfo info_flip = MappedInfoUnknown;

	for(size_t i = 0; i < ID_POSITIONS_SIZE; ++i) {
		for(size_t j = 0; j < ID_POSITIONS_SIZE; ++j) {
			if(i == j) {
				continue;
			}

			const Coordinate pos1 = positions->coordinates[i];
			const Coordinate pos2 = positions->coordinates[j];

			const Coordinate mapped_coordinate1 = mapped_coordinate[i];
			const Coordinate mapped_coordinate2 = mapped_coordinate[j];

			fprintf(stderr, "coords: %zu %zu <> %zu %zu\n", pos1.x, pos1.y, pos2.x, pos2.y);

			fprintf(stderr, "M coords: %zu %zu <> %zu %zu\n", mapped_coordinate1.x,
			        mapped_coordinate1.y, mapped_coordinate2.x, mapped_coordinate2.y);

			if(pos1.x == pos2.x) {
				if(mapped_coordinate1.x == mapped_coordinate2.x) {
					UPDATE_ROTATION(MappedInfoFalse);

					MappedInfo flip_type = get_flipped_info(pos1.y, pos2.y, mapped_coordinate1.y,
					                                        mapped_coordinate2.y);
					UPDATE_FLIP(flip_type);
				} else if(mapped_coordinate1.y == mapped_coordinate2.y) {
					UPDATE_ROTATION(MappedInfoTrue);

					MappedInfo flip_type = get_flipped_info(pos1.y, pos2.y, mapped_coordinate1.x,
					                                        mapped_coordinate2.x);
					UPDATE_FLIP(flip_type);
				} else {
					// this combination doesn't help
					ABORT_WITH_MESSAGE("implementation error: unhelpfull combination");
				}
			} else if(pos1.y == pos2.y) {

				if(mapped_coordinate1.x == mapped_coordinate2.x) {
					UPDATE_ROTATION(MappedInfoTrue);

					MappedInfo flip_type = get_flipped_info(pos1.x, pos2.x, mapped_coordinate1.y,
					                                        mapped_coordinate2.y);
					UPDATE_FLIP(flip_type);
				} else if(mapped_coordinate1.y == mapped_coordinate2.y) {
					UPDATE_ROTATION(MappedInfoFalse);

					MappedInfo flip_type = get_flipped_info(pos1.x, pos2.x, mapped_coordinate1.x,
					                                        mapped_coordinate2.x);
					UPDATE_FLIP(flip_type);
				} else {
					// this combination doesn't help
					ABORT_WITH_MESSAGE("implementation error: unhelpfull combination");
				}
			} else {
				// this combination doesn't help
			}
		}
	}

	// TODO: is the distance between nodes just 1, in the explaination it says it is the same?
	// but its always one or always 2 between all nodes is a difference?   the explanation
	// doesn#t state that and is written badly :( in the example it is 1,
	const size_t distance = 1;

	if(info_flip == MappedInfoUnknown || info_rotated == MappedInfoUnknown) {

		if(info_flip == MappedInfoUnknown && info_rotated == MappedInfoUnknown) {
			// we are in the real code, that has some positions, that are not on the same x y, we
			// have to do some math

			// just choose 0 and 1 arbitrary

			const size_t i = 0;
			const size_t j = 1;

			const Coordinate pos1 = positions->coordinates[i];
			const Coordinate pos2 = positions->coordinates[j];

			const Coordinate mapped_coordinate1 = mapped_coordinate[i];
			const Coordinate mapped_coordinate2 = mapped_coordinate[j];

			LightInfo2* info1 = TMAP_GET_MUT(LightMap2Impl, map, light_positions[i]);

			if(info1 == NULL) {
				ABORT_WITH_MESSAGE("invalid get of edge");
			}

			LightInfo2* info2 = TMAP_GET_MUT(LightMap2Impl, map, light_positions[j]);

			if(info2 == NULL) {
				ABORT_WITH_MESSAGE("invalid get of edge");
			}

			int64_t diff_x = ((int64_t)pos1.x - (int64_t)pos2.x) / (int64_t)distance;
			int64_t diff_y = ((int64_t)pos1.y - (int64_t)pos2.y) / (int64_t)distance;

			int64_t m_diff_x = (int64_t)mapped_coordinate1.x - (int64_t)mapped_coordinate2.x;
			int64_t m_diff_y = (int64_t)mapped_coordinate1.y - (int64_t)mapped_coordinate2.y;

			fprintf(stderr, "DIFF: %ld %ld <> %ld %ld\n", diff_x, diff_y, m_diff_x, m_diff_y);

			if(diff_x == m_diff_x) {
				info_rotated = MappedInfoFalse;

				if(diff_y < 0) {
					if(m_diff_y < 0) {
						info_flip = MappedInfoFalse;
					} else if(m_diff_y == 0) {
						ABORT_WITH_MESSAGE("implementation error");
					} else {
						info_flip = MappedInfoTrue;
					}
				} else if(diff_y == 0) {
					ABORT_WITH_MESSAGE("implementation error");
				} else {
					if(m_diff_y < 0) {
						info_flip = MappedInfoTrue;
					} else if(m_diff_y == 0) {
						ABORT_WITH_MESSAGE("implementation error");
					} else {
						info_flip = MappedInfoFalse;
					}
				}

			} else if(diff_y == m_diff_x) {
				info_rotated = MappedInfoTrue;

				if(diff_x < 0) {
					if(m_diff_y < 0) {
						info_flip = MappedInfoFalse;
					} else if(m_diff_y == 0) {
						ABORT_WITH_MESSAGE("implementation error");
					} else {
						info_flip = MappedInfoTrue;
					}
				} else if(diff_x == 0) {
					ABORT_WITH_MESSAGE("implementation error");
				} else {
					if(m_diff_y < 0) {
						info_flip = MappedInfoTrue;
					} else if(m_diff_y == 0) {
						ABORT_WITH_MESSAGE("implementation error");
					} else {
						info_flip = MappedInfoFalse;
					}
				}

			} else {
				ABORT_WITH_MESSAGE("implementation error");
			}

		} else {
			ABORT_WITH_MESSAGE("implementation error");
		}
	}

	fprintf(stderr, "flipped: %d rotated: %d\n", info_flip, info_rotated);

	// determine which real world position the left edge has

	// juts use the first one, we do arithmetic, no graph algorithm for this
	const size_t light_idx = 0;

	LightInfo2* info = TMAP_GET_MUT(LightMap2Impl, map, light_positions[light_idx]);

	if(info == NULL) {
		ABORT_WITH_MESSAGE("invalid get of edge");
	}

	if(info->array_idx == INITIAL_ARRAY_IDX) {
		ABORT_WITH_MESSAGE("implementation error");
	}

	const Coordinate distance_pos =
	    (Coordinate){.x = info->array_idx % array_size, .y = info->array_idx / array_size};

#define CHECKED_SUB(res, a, b) \
	if((b) > (a)) { \
		ABORT_WITH_MESSAGE("implementation error: sub would underflow"); \
	} \
	res = (a) - (b)

	fprintf(stderr, "distance_pos: %zu %zu pos: %zu %zu\n", distance_pos.x, distance_pos.y,
	        positions[light_idx].coordinates->x, positions[light_idx].coordinates->y);

	size_t edge_x = 0;
	size_t edge_y = 0;

	if(info_flip == MappedInfoTrue) {
		CHECKED_SUB(edge_x, positions[light_idx].coordinates->x, (distance_pos.y * distance));

		CHECKED_SUB(edge_y, positions[light_idx].coordinates->y, (distance_pos.x * distance));
	} else {
		CHECKED_SUB(edge_x, positions[light_idx].coordinates->x, (distance_pos.x * distance));

		CHECKED_SUB(edge_y, positions[light_idx].coordinates->y, (distance_pos.y * distance));
	}

	const Coordinate edge_pos = {.x = edge_x, .y = edge_y};

	// get the offset for the final position

	LightInfo2* final_info = TMAP_GET_MUT(LightMap2Impl, map, id_for_coordinates);

	if(final_info == NULL) {
		ABORT_WITH_MESSAGE("invalid get of edge");
	}

	if(final_info->array_idx == INITIAL_ARRAY_IDX) {
		ABORT_WITH_MESSAGE("implementation error");
	}

	const Coordinate final_pos_array = (Coordinate){.x = final_info->array_idx % array_size,
	                                                .y = final_info->array_idx / array_size};

	fprintf(stderr, "flip: %d rotated: %d\n", info_flip, info_rotated);

	size_t final_x = 0;
	size_t final_y = 0;
	if(info_flip == MappedInfoTrue) {

		const Coordinate flipped_edge_pos = {.x = edge_pos.x + ((array_size - 1) * distance),
		                                     .y = edge_pos.y + ((array_size - 1) * distance)};

		if(info_rotated == MappedInfoTrue) {

		} else {

			fprintf(stderr, "edge: %zu %zu  final: %zu %zu flipped: %zu %zu\n", edge_pos.x,
			        edge_pos.y, final_pos_array.x, final_pos_array.y, flipped_edge_pos.x,
			        flipped_edge_pos.y);

			CHECKED_SUB(final_x, flipped_edge_pos.x, (final_pos_array.x * distance));

			final_y = edge_pos.y + (final_pos_array.y * distance);
		}

	} else {
		final_x = edge_pos.x + (final_pos_array.x * distance);

		final_y = edge_pos.y + (final_pos_array.y * distance);

		if(info_rotated == MappedInfoTrue) {
			const size_t temp = final_x;
			final_x = final_y;
			final_y = temp;
		}
	}

	const Coordinate final_pos = {.x = final_x, .y = final_y};

	return final_pos;
}

static DayResult solve_part2(const tstr* input, const bool is_example) {

	IdPositions positions = {};
	Light id_for_coordinates = {};
	if(is_example) {
		// In the above example, if you were to instead place the light with ID 1 at 11,20,
		// place the light with ID 2 at 10,22, and place the light with ID 3 at 12,20
		positions = (IdPositions){.coordinates = {(Coordinate){.x = 11, .y = 20},
		                                          (Coordinate){
		                                              .x = 10,
		                                              .y = 22,
		                                          },
		                                          (Coordinate){.x = 12, .y = 20}}};
		id_for_coordinates = (Light){.value = 7};
	} else {
		// The light with ID 1 goes at coordinates 47,30.
		// The light with ID 2 goes at coordinates 29,59.
		// The light with ID 3 goes at coordinates 56,35.
		positions = (IdPositions){.coordinates = {(Coordinate){.x = 47, .y = 30.},
		                                          (Coordinate){.x = 29, .y = 59},
		                                          (Coordinate){.x = 56, .y = 35}}};
		id_for_coordinates = (Light){.value = 2026};
	}

	// Example rotation (by hand)
	//             4--9--2 <- 10,22
	//             |  |  |
	//   11,20  -> 1--6--5
	//             |  |  |
	//             3--8--7
	//             ^
	//             |
	//             12,20

	// 4--1--3
	// |  |  |
	// 9--6--8
	// |  |  |
	// 2--5--7

	LightMap2 map = TMAP_EMPTY(LightMap2Impl);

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

			add_light_pair2(&map, (Light){.value = first_num}, (Light){.value = second_num});
		}
	}

	Coordinate position = determine_coordinates(&map, &positions, id_for_coordinates);

	if(position.x == INITIAL_COORDINATE_POS || position.y == INITIAL_COORDINATE_POS) {
		ABORT_WITH_MESSAGE("missing position for node");
	}

	tstr str = tstr_from("");

	TStrResult res = tstr_fmt(&str, SIZE_T_FMT "," SIZE_T_FMT, position.x, position.y);

	if(res != TStrResultOk) {
		ABORT_WITH_MESSAGE("octal string from number error");
	}

	DayResult result = DAY_RESULT_STRING(str);
	return result;

	//
}

static DayResult solve_day06(const tstr* input, const bool is_example, const DayPart part) {

	if(part == DayPart1) {
		return solve_part1(input);
	}

	return solve_part2(input, is_example);
}

static const DayStruct day06 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSingle,
            .first = TSTR_STATIC_LIT_CONST("example.txt"),
            .second = TSTR_STATIC_LIT_CONST(""),
        },
    .solve_fn = solve_day06,
    .results = {.example =
                    {
                        .first = DAY_RESULT_NUMBER(6),
                        .second = DAY_RESULT_STRING(TSTR_LIT("12,22")),
                    },
                .real = {.first = {.has_result = true, .result = DAY_RESULT_NUMBER(1555)},
                         .second = {.has_result = false, .result = DAY_RESULT_NUMBER(-1)}}},
};

REGISTER_AOC_DAY(6, day06)
