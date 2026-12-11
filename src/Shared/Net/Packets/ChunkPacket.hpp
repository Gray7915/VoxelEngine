#pragma once
#include "utils/types.hpp"
#include "Net/Buffer.hpp"
#include "Net/WriteFunctions.hpp"
#include "Net/ReadFunctions.hpp"

namespace Net
{
	constexpr u32 MaxElements = 256;
	struct ChunkPacket
	{
		int numElements;
		int elements[MaxElements];

		void Write(Buffer &buffer)
		{
			WriteInteger(buffer, numElements);
			for (int i = 0; i < numElements; i++)
			{
				WriteInteger(buffer, elements[i]);
			}
		}

		void Read(Buffer &buffer)
		{
			ReadInteger(buffer, numElements);
			for (int i = 0; i < numElements; ++i)
				ReadInteger(buffer, elements[i]);
		}
	};
}
