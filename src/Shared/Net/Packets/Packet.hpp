#pragma once
#include "utils/types.hpp"
struct Packet
{
	enum PacketTypeEnum
	{
		PACKET_HELLO
	};

	u8 packetType;

	union
	{
	};
};