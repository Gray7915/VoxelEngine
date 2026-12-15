#pragma once
#include "utils/types.hpp"
#include "Net/Buffer.hpp"
#include "Net/WriteFunctions.hpp"
#include "Net/ReadFunctions.hpp"
#include "Net/Packets/PacketTypes.hpp"

namespace Net
{
	constexpr u32 MaxElements = 256;

	struct ChunkPacket
	{
		static constexpr PacketType Type = PacketType::Chunk;
		static constexpr u32 MaxSize = 4 + MaxElements * 4;

		int numElements = 0;
		int elements[MaxElements]{};

		void Write(Buffer &buffer) const
		{
			WriteInteger(buffer, numElements);
			for (int i = 0; i < numElements; ++i)
				WriteInteger(buffer, elements[i]);
		}

		bool Read(Buffer &buffer)
		{
			if (buffer.index > buffer.size || buffer.size - buffer.index < 4)
				return false;

			const u32 count = ReadInteger(buffer);
			if (count > MaxElements || count > (buffer.size - buffer.index) / 4)
				return false;

			numElements = static_cast<int>(count);
			for (int i = 0; i < numElements; ++i)
				elements[i] = static_cast<int>(ReadInteger(buffer));

			return true;
		}
	};
}