#pragma once

#include "utils/types.hpp"
#include "Net/Buffer.hpp"

namespace Net
{
	inline void WriteInteger(Buffer &buffer, u32 value)
	{
		assert(buffer.index <= buffer.size && buffer.size - buffer.index >= 4);

		u8 *p = buffer.data + buffer.index;
		p[0] = static_cast<u8>(value);
		p[1] = static_cast<u8>(value >> 8);
		p[2] = static_cast<u8>(value >> 16);
		p[3] = static_cast<u8>(value >> 24);

		buffer.index += 4;
	}

	inline void WriteFloat(Buffer &buffer, f32 value)
	{
		static_assert(sizeof(f32) == 4 && std::numeric_limits<f32>::is_iec559);
		WriteInteger(buffer, std::bit_cast<u32>(value));
	}

	inline void WriteByte(Buffer &buffer, u8 value)
	{
		assert(buffer.index < buffer.size);

		buffer.data[buffer.index] = value;
		buffer.index += 1;
	}

	inline void WriteShort(Buffer &buffer, u16 value)
	{
		assert(buffer.index <= buffer.size && buffer.size - buffer.index >= 2);

		u8 *p = buffer.data + buffer.index;
		p[0] = static_cast<u8>(value);
		p[1] = static_cast<u8>(value >> 8);

		buffer.index += 2;
	}
}