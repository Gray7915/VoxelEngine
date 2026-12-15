#pragma once
#include "utils/types.hpp"

namespace Net
{
	enum class PacketType : u8
	{
		Chunk = 1,
		PlayerPosition = 2
	};
}