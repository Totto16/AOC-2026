#include "helpers/base.h"

#include <tmap.h>
#include <tvec.h>

typedef enum : uint8_t {
	LineTypeAbs = 0,
	LineTypeRel,
	LineTypeBtw,
	LineTypeMax,
} LineType;

typedef struct {
	tstr_view name;
} NodeName;

typedef struct {
	NodeName src;
	uint64_t x;
	uint64_t y;
} LineAbs;

typedef struct {
	NodeName src;
	int64_t rel_x;
	int64_t rel_y;
	NodeName rel_to;
} LineRel;

typedef struct {
	NodeName src;
	NodeName dest_start;
	NodeName dest_end;
} LineBtw;

typedef struct {
	LineType type;
	union {
		LineAbs abs;
		LineRel rel;
		LineBtw btw;
	} data;
} Line;

static bool is_valid_number_cont(const char character) {
	return character >= '0' && character <= '9';
}

static bool is_valid_number_start(const char character) {
	if(character >= '0' && character <= '9') {
		return true;
	}

	if(character == '-') {
		return true;
	}

	if(character == '+') {
		return true;
	}

	return false;
}

typedef enum : uint8_t {
	ParseStateInitial = 0,
	ParseStateDetection,
	ParseStateHaveAbs,
	ParseStateHaveRel,
	ParseStateHaveBtw,
} ParseState;

static Line parse_line_from_str(tstr_view input) {

	ParseState state = ParseStateInitial;
	uint8_t sub_state = 0;
	tstr_view acc = (tstr_view){.data = input.data, .len = 0};

	Line result = {.type = LineTypeMax, .data = {}};
	NodeName src = {.name = TSTR_EMPTY_VIEW};

	for(size_t i = 0; i < input.len; ++i) {
		const char character = input.data[i];

		switch(state) {
			case ParseStateInitial: {
				if(character == ' ') {
					src.name = acc;
					acc = (tstr_view){.data = input.data + i, .len = 0};
					state = ParseStateDetection;
				} else {
					acc.len++;
				}
				break;
			}
			case ParseStateDetection: {
				if(acc.len == 0) {
					if(character != 'i') {
						return (Line){.type = LineTypeMax, .data = {}};
					}
					acc.len++;
				} else if(acc.len == 1) {
					if(character != 's') {
						return (Line){.type = LineTypeMax, .data = {}};
					}
					acc.len++;
				} else if(acc.len == 2) {
					if(character != ' ') {
						return (Line){.type = LineTypeMax, .data = {}};
					}
					acc.len++;
				} else {
					if(character == 'a') {
						state = ParseStateHaveAbs;
						result = (Line){
						    .type = LineTypeAbs,
						    .data =
						        {
						            .abs =
						                {
						                    .src = src,
						                    .x = 0,
						                    .y = 0,
						                },
						        },
						};

						// skip to the numbers
						const tstr_view check_pattern = TSTR_VIEW_LIT("at ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
					} else if(character == 'b') {
						state = ParseStateHaveBtw;
						result = (Line){
						    .type = LineTypeBtw,
						    .data =
						        {
						            .btw =
						                {
						                    .src = src,
						                    .dest_start = {.name = TSTR_EMPTY_VIEW},
						                    .dest_end = {.name = TSTR_EMPTY_VIEW},
						                },
						        },
						};

						// skip to the letters
						const tstr_view check_pattern = TSTR_VIEW_LIT("between ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};

					} else if(is_valid_number_start(character)) {
						state = ParseStateHaveRel;
						result = (Line){
						    .type = LineTypeRel,
						    .data =
						        {
						            .rel =
						                {
						                    .src = src,
						                    .rel_x = 0,
						                    .rel_y = 0,
						                    .rel_to = {.name = TSTR_EMPTY_VIEW},
						                },
						        },
						};

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i, .len = 1};
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				}

				break;
			}
			case ParseStateHaveAbs: {
				if(sub_state == 0) {
					if(is_valid_number_cont(character)) {
						acc.len++;
					} else if(character == ',') {

						uint64_t num = 0;
						bool res_ok = tstr_view_to_uint64_t(acc, &num);

						if(!res_ok) {
							ABORT_WITH_MESSAGE("can't get uint64_t from view");
						}

						result.data.abs.x = num;

						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
						sub_state = 1;
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else if(sub_state == 1) {
					if(is_valid_number_cont(character)) {
						acc.len++;

						if(i + 1 == input.len) {
							uint64_t num = 0;
							bool res_ok = tstr_view_to_uint64_t(acc, &num);

							if(!res_ok) {
								ABORT_WITH_MESSAGE("can't get uint64_t from view:"
								                   "'" TSTR_FMT "'",
								                   TSV_FMT_ARGS(acc));
							}

							result.data.abs.y = num;

							acc = (tstr_view){.data = input.data + i, .len = 0};
							sub_state = 2;
						}
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else {
					return (Line){.type = LineTypeMax, .data = {}};
				}

				break;
			}
			case ParseStateHaveRel: {
				if(sub_state == 0) {
					if(is_valid_number_cont(character)) {
						acc.len++;
					} else if(character == ',') {

						int64_t num = 0;
						bool res_ok = tstr_view_to_int64_t(acc, &num);

						if(!res_ok) {
							ABORT_WITH_MESSAGE("can't get int64_t from view:"
							                   "'" TSTR_FMT "'",
							                   TSV_FMT_ARGS(acc));
						}

						result.data.rel.rel_x = num;

						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
						sub_state = 1;
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else if(sub_state == 1) {
					if(acc.len == 0) {
						if(!is_valid_number_start(character)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}
						acc.len++;
					} else if(is_valid_number_cont(character)) {
						acc.len++;
					} else if(character == ' ') {

						int64_t num = 0;
						bool res_ok = tstr_view_to_int64_t(acc, &num);

						if(!res_ok) {
							ABORT_WITH_MESSAGE("can't get int64_t from view:"
							                   "'" TSTR_FMT "'",
							                   TSV_FMT_ARGS(acc));
						}

						result.data.rel.rel_y = num;

						sub_state = 2;

						// skip to the final letter
						const tstr_view check_pattern = TSTR_VIEW_LIT(" from ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};
					} else {
						return (Line){.type = LineTypeMax, .data = {}};
					}
				} else if(sub_state == 2) {

					acc.len++;

					if(i + 1 == input.len) {
						result.data.rel.rel_to = (NodeName){.name = acc};

						acc = (tstr_view){.data = input.data + i, .len = 0};
						sub_state = 3;
					}

				} else {
					return (Line){.type = LineTypeMax, .data = {}};
				}

				break;
			}
			case ParseStateHaveBtw: {
				if(sub_state == 0) {
					if(character == ' ') {

						result.data.btw.dest_start = (NodeName){.name = acc};

						sub_state = 1;

						// skip to the final letter
						const tstr_view check_pattern = TSTR_VIEW_LIT(" and ");

						if(i + check_pattern.len >= input.len) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						if(!tstr_view_eq_view(
						       (tstr_view){.data = input.data + i, .len = check_pattern.len},
						       check_pattern)) {
							return (Line){.type = LineTypeMax, .data = {}};
						}

						i = i + (check_pattern.len - 1);

						// set the accumulator correctly
						acc = (tstr_view){.data = input.data + i + 1, .len = 0};

					} else {
						acc.len++;
					}
				} else if(sub_state == 1) {

					acc.len++;

					if(i + 1 == input.len) {
						result.data.btw.dest_end = (NodeName){.name = acc};

						acc = (tstr_view){.data = input.data + i, .len = 0};
						sub_state = 2;
					}

				} else {
					return (Line){.type = LineTypeMax, .data = {}};
				}

				break;
			}
			default: {
				return (Line){.type = LineTypeMax, .data = {}};
			}
		}
	}

	if(result.type == LineTypeAbs) {
		if(sub_state != 2) {
			return (Line){.type = LineTypeMax, .data = {}};
		}
	} else if(result.type == LineTypeRel) {
		if(sub_state != 3) {
			return (Line){.type = LineTypeMax, .data = {}};
		}
	} else if(result.type == LineTypeBtw) {
		if(sub_state != 2) {
			return (Line){.type = LineTypeMax, .data = {}};
		}
	}

	return result;
}

[[maybe_unused]] static void print_line(FILE* stream, const Line* line) {
	switch(line->type) {
		case LineTypeAbs: {
			const LineAbs* abs = &(line->data.abs);

			fprintf(stream, "abs " TSTR_FMT " " UINT64_T_FMT "," UINT64_T_FMT,
			        TSV_FMT_ARGS(abs->src.name), abs->x, abs->y);

			break;
		}
		case LineTypeRel: {
			const LineRel* rel = &(line->data.rel);

			fprintf(stream, "rel " TSTR_FMT " " INT64_T_FMT "," INT64_T_FMT " to " TSTR_FMT,
			        TSV_FMT_ARGS(rel->src.name), rel->rel_x, rel->rel_y,
			        TSV_FMT_ARGS(rel->rel_to.name));

			break;
		}
		case LineTypeBtw: {
			const LineBtw* btw = &(line->data.btw);

			fprintf(stream, "btw " TSTR_FMT " -> " TSTR_FMT " and " TSTR_FMT,
			        TSV_FMT_ARGS(btw->src.name), TSV_FMT_ARGS(btw->dest_start.name),
			        TSV_FMT_ARGS(btw->dest_end.name));

			break;
		}

		default: {
			ABORT_WITH_MESSAGE("invalid line type");
		}
	}
}

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(Line)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */

typedef TVEC_TYPENAME(Line) LineArray;

typedef struct {
	size_t idx;
} LineIdx;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type) */
TVEC_DEFINE_AND_IMPLEMENT_VEC_TYPE(LineIdx)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type) */

typedef TVEC_TYPENAME(LineIdx) LineIdxArray;

typedef int64_t CoordinatePoint;

typedef struct {
	CoordinatePoint x;
	CoordinatePoint y;
} Position;

typedef struct {
	Position pos;
} NodeInfo;

/* NOLINTBEGIN(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_DEFINE_AND_IMPLEMENT_MAP_TYPE(NodeName, node_name, NodeInfo, NodeMapImplD7)
/* NOLINTEND(misc-use-internal-linkage,totto-function-passing-type,clang-analyzer-core.FixedAddressDereference,bugprone-easily-swappable-parameters)
 */
TMAP_HASH_FUNC_SIG(NodeName, node_name) {
	return TMAP_HASH_BYTES(key.name.data, key.name.len);
}

TMAP_EQ_FUNC_SIG(NodeName, node_name) {
	return tstr_view_eq_view(key1.name, key2.name);
}
typedef TMAP_TYPENAME_MAP(NodeMapImplD7) NodeMap;

static inline CoordinatePoint add_relative_coords(const CoordinatePoint src,
                                                  const CoordinatePoint rel) {
	return src + rel;
}

static inline CoordinatePoint sub_relative_coords(const CoordinatePoint src,
                                                  const CoordinatePoint rel) {
	return src - rel;
}

static inline CoordinatePoint get_halfpoint(const CoordinatePoint start,
                                            const CoordinatePoint end) {

	// NOTE: the truncation, when the sum is not a multiple of 2 is intended
	return (start + end) / 2;
}

static inline CoordinatePoint get_halfpoint_reversed(const CoordinatePoint start,
                                                     const CoordinatePoint end) {

	// NOTE: the truncation, when the sum is not a multiple of 2 is intended
	return (2 * start) - end;
}

static bool try_resolve_line(NodeMap* map, const Line* line);

static bool try_resolve_line_part2(NodeMap* map, const Line* line) {
	bool part1_resolved = try_resolve_line(map, line);

	if(part1_resolved) {
		return part1_resolved;
	}

	switch(line->type) {
		case LineTypeAbs: {
			ABORT_WITH_MESSAGE("an abs line should never end here");
		}
		case LineTypeRel: {
			const LineRel* rel = &(line->data.rel);

			// if the source node has already and entry, reformulate this and then solve it

			const NodeInfo* src_entry = TMAP_GET(NodeMapImplD7, map, rel->src);

			if(src_entry == NULL) {
				return false;
			}

			// original equation:
			// src = dest + rel
			// => dest = src - rel

			const CoordinatePoint pos_x = sub_relative_coords(src_entry->pos.x, rel->rel_x);

			const CoordinatePoint pos_y = sub_relative_coords(src_entry->pos.y, rel->rel_y);

			NodeInfo info = {.pos = {
			                     .x = pos_x,
			                     .y = pos_y,
			                 }};

			fprintf(stderr, "REL: resolved: %zu %zu\n", pos_x, pos_y);

			TmapInsertResult insert_result =
			    TMAP_INSERT(NodeMapImplD7, map, rel->rel_to, info, false);

			if(insert_result != TmapInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			return true;
		}
		case LineTypeBtw: {
			const LineBtw* btw = &(line->data.btw);

			// if tow of the involved nodes have already and entry, reformulate this and then solve
			// it

			const NodeInfo* src_entry = TMAP_GET(NodeMapImplD7, map, btw->src);

			if(src_entry == NULL) {
				return false;
			}

			const NodeInfo* start_entry = TMAP_GET(NodeMapImplD7, map, btw->dest_start);

			const NodeInfo* end_entry = TMAP_GET(NodeMapImplD7, map, btw->dest_end);

			if(start_entry == NULL && end_entry == NULL) {
				return false;
			}

			if(start_entry != NULL && end_entry != NULL) {
				ABORT_WITH_MESSAGE("should be unreachable");
			}

			if(start_entry != NULL) {

				// original equation:
				// src = (start + end) / 2
				// => end =  (2 * src) - start

				const CoordinatePoint pos_x =
				    get_halfpoint_reversed(src_entry->pos.x, start_entry->pos.x);

				const CoordinatePoint pos_y =
				    get_halfpoint_reversed(src_entry->pos.y, start_entry->pos.y);

				NodeInfo info = {.pos = {
				                     .x = pos_x,
				                     .y = pos_y,
				                 }};

				fprintf(stderr, "BTW: resolved: %zu %zu\n", pos_x, pos_y);

				TmapInsertResult insert_result =
				    TMAP_INSERT(NodeMapImplD7, map, btw->dest_end, info, false);

				if(insert_result != TmapInsertResultOk) {
					ABORT_WITH_MESSAGE("invalid insert");
				}

				return true;
			} else {

				// original equation:
				// src = (start + end) / 2
				// => start =  (2 * src) - end

				const CoordinatePoint pos_x =
				    get_halfpoint_reversed(src_entry->pos.x, end_entry->pos.x);

				const CoordinatePoint pos_y =
				    get_halfpoint_reversed(src_entry->pos.y, end_entry->pos.y);

				NodeInfo info = {.pos = {
				                     .x = pos_x,
				                     .y = pos_y,
				                 }};

				fprintf(stderr, "BTW: resolved: %zu %zu\n", pos_x, pos_y);

				TmapInsertResult insert_result =
				    TMAP_INSERT(NodeMapImplD7, map, btw->dest_start, info, false);

				if(insert_result != TmapInsertResultOk) {
					ABORT_WITH_MESSAGE("invalid insert");
				}

				return true;
			}
		}

		default: {
			ABORT_WITH_MESSAGE("invalid line type");
		}
	}
}

static void find_more_results(NodeMap* map, LineIdxArray* to_process, const LineArray* lines) {

	// for our custom example this is the reasoning
	// (1,1) = (-3,-3) + B =>  B = (4,4)
	// (3,3) = [X + (4,4)] / 2 => X = (2,2)

	while(TVEC_LENGTH(LineIdx, *to_process) != 0) {

		bool progress = false;

		for(size_t i = 0; i < TVEC_LENGTH(LineIdx, *to_process); ++i) {

			const LineIdx idx = TVEC_AT(LineIdx, *to_process, i);

			const Line line = TVEC_AT(Line, *lines, idx.idx);

			fprintf(stderr, "Parsed line: ");
			print_line(stderr, &line);
			fprintf(stderr, "\n");

			bool resolved = try_resolve_line_part2(map, &line);

			fprintf(stderr, "resolved: %d\n", resolved);

			if(resolved) {
				progress = true;

				TVEC_SWAP_REMOVE(LineIdx, to_process, i);

				// we break, as the size of the vector changes, so it's generally safer to just
				// restart the whole loop
				break;
			}
		}

		if(!progress) {
			// in part 2 we need to resolve ALL nodes
			ABORT_WITH_MESSAGE("deadlock on trying to resolve all nodes");
			break;
		}
	}
}

static bool try_resolve_line(NodeMap* map, const Line* line) {
	switch(line->type) {
		case LineTypeAbs: {
			ABORT_WITH_MESSAGE("an abs line should never end here");
		}
		case LineTypeRel: {
			const LineRel* rel = &(line->data.rel);

			const NodeInfo* entry = TMAP_GET(NodeMapImplD7, map, rel->rel_to);

			if(entry == NULL) {
				return false;
			}

			const CoordinatePoint pos_x = add_relative_coords(entry->pos.x, rel->rel_x);

			const CoordinatePoint pos_y = add_relative_coords(entry->pos.y, rel->rel_y);

			NodeInfo info = {.pos = {
			                     .x = pos_x,
			                     .y = pos_y,
			                 }};

			TmapInsertResult insert_result = TMAP_INSERT(NodeMapImplD7, map, rel->src, info, false);

			if(insert_result != TmapInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			return true;
		}
		case LineTypeBtw: {
			const LineBtw* btw = &(line->data.btw);

			const NodeInfo* start_entry = TMAP_GET(NodeMapImplD7, map, btw->dest_start);

			if(start_entry == NULL) {
				return false;
			}

			const NodeInfo* end_entry = TMAP_GET(NodeMapImplD7, map, btw->dest_end);

			if(end_entry == NULL) {
				return false;
			}

			const CoordinatePoint pos_x = get_halfpoint(start_entry->pos.x, end_entry->pos.x);

			const CoordinatePoint pos_y = get_halfpoint(start_entry->pos.y, end_entry->pos.y);

			NodeInfo info = {.pos = {
			                     .x = pos_x,
			                     .y = pos_y,
			                 }};

			TmapInsertResult insert_result = TMAP_INSERT(NodeMapImplD7, map, btw->src, info, false);

			if(insert_result != TmapInsertResultOk) {
				ABORT_WITH_MESSAGE("invalid insert");
			}

			return true;
		}

		default: {
			ABORT_WITH_MESSAGE("invalid line type");
		}
	}
}

static DayResult solve_day07(const tstr* input, const bool is_example, const DayPart part) {

	LineArray lines = TVEC_EMPTY(Line);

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

		Line line = parse_line_from_str(part);

		if(line.type >= LineTypeMax) {
			ABORT_WITH_MESSAGE("invalid input");
		}

		TvecResult push_res = TVEC_PUSH(Line, &lines, line);

		if(push_res != TvecResultOk) {
			ABORT_WITH_MESSAGE("array push OOM");
		}
	}

	// setup the process queue, it contains the lines to be processed (as idx into the lines array)
	LineIdxArray to_process = TVEC_EMPTY(LineIdx);

	NodeMap map = TMAP_EMPTY(NodeMapImplD7);

	for(size_t i = 0; i < TVEC_LENGTH(Line, lines); ++i) {
		const Line line = TVEC_AT(Line, lines, i);

		switch(line.type) {
			case LineTypeAbs: {

				NodeName src = line.data.abs.src;
				NodeInfo info = {.pos = {
				                     .x = line.data.abs.x,
				                     .y = line.data.abs.y,
				                 }};

				TmapInsertResult insert_result = TMAP_INSERT(NodeMapImplD7, &map, src, info, false);

				if(insert_result != TmapInsertResultOk) {
					ABORT_WITH_MESSAGE("invalid insert");
				}

				break;
			}
			case LineTypeRel:
			case LineTypeBtw: {

				TvecResult push_res = TVEC_PUSH(LineIdx, &to_process, (LineIdx){.idx = i});

				if(push_res != TvecResultOk) {
					ABORT_WITH_MESSAGE("array push OOM");
				}

				break;
			}

			default: {
				ABORT_WITH_MESSAGE("invalid line type");
			}
		}
	}

	while(TVEC_LENGTH(LineIdx, to_process) != 0) {

		bool progress = false;

		for(size_t i = 0; i < TVEC_LENGTH(LineIdx, to_process); ++i) {

			const LineIdx idx = TVEC_AT(LineIdx, to_process, i);

			const Line line = TVEC_AT(Line, lines, idx.idx);

			bool resolved = try_resolve_line(&map, &line);

			if(resolved) {
				progress = true;

				TVEC_SWAP_REMOVE(LineIdx, &to_process, i);

				// we break, as the size of the vector changes, so it's generally safer to just
				// restart the whole loop
				break;
			}
		}

		if(!progress) {

			// some nodes don't need resolving apparently, so I was doing this in the incorrect
			// order but it works and is fast enough for part 1 :)
			break;
		}
	}

	if(part == DayPart2) {
		find_more_results(&map, &to_process, &lines);
	}

	NodeName final_node;
	if(part == DayPart1) {
		final_node = (NodeName){.name = TSTR_VIEW_LIT("SHOVEL")};
	} else {
		final_node = (NodeName){.name = TSTR_VIEW_LIT("X")};
	}

	const NodeInfo* entry = TMAP_GET(NodeMapImplD7, &map, final_node);

	if(entry == NULL) {
		ABORT_WITH_MESSAGE("final node not resolved");
	}

	tstr str = tstr_from("");

	TStrResult res = tstr_fmt(&str, UINT64_T_FMT "," UINT64_T_FMT, entry->pos.x, entry->pos.y);

	if(res != TStrResultOk) {
		ABORT_WITH_MESSAGE("octal string from number error");
	}

	// TODO: free here

	UNUSED(is_example);

	DayResult result = DAY_RESULT_STRING(str);
	return result;
}

static const DayStruct day07 = {
    .input = {.type = InputTypeSingle,
              .first = TSTR_STATIC_LIT_CONST("input.txt"),
              .second = TSTR_STATIC_LIT_CONST("")},
    .examples =
        {
            .type = InputTypeSeparate,
            .first = TSTR_STATIC_LIT_CONST("example_1.txt"),
            .second = TSTR_STATIC_LIT_CONST("example_2.txt"),
        },
    .solve_fn = solve_day07,
    .results = {.example =
                    {
                        .first = DAY_RESULT_STRING_CONST(TSTR_LIT_CONST("10185,13797")),
                        .second = DAY_RESULT_STRING_CONST(TSTR_LIT_CONST("2,2")),
                    },
                .real = {.first = {.has_result = true,
                                   .result =
                                       DAY_RESULT_STRING_CONST(TSTR_LIT_CONST("15512,14274"))},
                         .second = {.has_result = false, .result = DAY_RESULT_NUMBER_CONST(-1)}}},
};

REGISTER_AOC_DAY(7, day07)
