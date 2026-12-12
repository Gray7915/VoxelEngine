#pragma once

#include "utils/types.hpp"
#include "Net/Buffer.hpp"
#include <assert.h>

namespace Net
{
	inline u32 ReadInteger(Buffer &buffer)
	{
		assert(buffer.index <= buffer.size && buffer.size - buffer.index >= 4);

		const u8 *p = buffer.data + buffer.index;
		u32 value = static_cast<u32>(p[0]) | static_cast<u32>(p[1]) << 8 | static_cast<u32>(p[2]) << 16 | static_cast<u32>(p[3]) << 24;

		buffer.index += 4;
		return value;
	}

	inline f32 ReadFloat(Buffer &buffer)
	{
		return std::bit_cast<f32>(ReadInteger(buffer));
	}

	inline u8 ReadByte(Buffer &buffer)
	{
		assert(buffer.index < buffer.size);

		u8 value = buffer.data[buffer.index];
		buffer.index += 1;
		return value;
	}

	inline u16 ReadShort(Buffer &buffer)
	{
		assert(buffer.index <= buffer.size && buffer.size - buffer.index >= 2);

		const u8 *p = buffer.data + buffer.index;
		u16 value = static_cast<u16>(p[0] | (p[1] << 8));

		buffer.index += 2;
		return value;
	}
}