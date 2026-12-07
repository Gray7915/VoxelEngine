#pragma once

#include "utils/types.hpp"

struct Constants
{
	static constexpr u16 CHUNK_WIDTH = 32;
	static constexpr u16 CHUNK_HEIGHT = 32;
	static constexpr u16 CHUNK_DEPTH = 32;
	static constexpr u16 CHUNK_VOLUME = CHUNK_WIDTH * CHUNK_HEIGHT * CHUNK_DEPTH;

	static constexpr u16 NEIGHBOR_CHUNK_WIDTH = CHUNK_WIDTH + 1;
	static constexpr u16 NEIGHBOR_CHUNK_HEIGHT = CHUNK_HEIGHT;
	static constexpr u16 NEIGHBOR_CHUNK_DEPTH = 4;
	static constexpr u16 NEIGHBOR_CHUNK_VOLUME = NEIGHBOR_CHUNK_WIDTH * NEIGHBOR_CHUNK_HEIGHT * NEIGHBOR_CHUNK_DEPTH;
};
