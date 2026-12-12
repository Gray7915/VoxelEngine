#pragma once

#include "utils/types.hpp"
namespace Net
{
	struct Buffer
	{
		u8 *data;  // pointer to buffer data
		u32 size;  // size of buffer data (bytes)
		u32 index; // index of next byte to be read/written
	};
}
