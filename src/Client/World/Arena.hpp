#pragma once

#include "rendering/device.hpp"
#include "rendering/buffer.hpp"

#include <map>
#include <optional>
#include <vector>

namespace Core
{
	struct ArenaAllocation
	{
		vk::DeviceSize offset = 0;
		vk::DeviceSize size = 0;
	};

	class Arena
	{
	public:
		Arena(Device &device, vk::DeviceSize capacity, vk::DeviceSize stagingPerFrame, u32 framesInFlight);
		~Arena() = default;

		void beginFrame(u32 frameIndex);

		std::optional<ArenaAllocation> upload(const vk::raii::CommandBuffer &cmd, const void *data, vk::DeviceSize size, vk::DeviceSize alignment);

		void free(const ArenaAllocation &allocation);
		void endUploads(const vk::raii::CommandBuffer &cmd) const;
		const vk::raii::Buffer &getBuffer() const { return arena.getBuffer(); }

	private:
		std::optional<vk::DeviceSize> allocate(vk::DeviceSize size, vk::DeviceSize alignment);
		void release(ArenaAllocation allocation);
		Buffer arena;
		std::map<vk::DeviceSize, vk::DeviceSize> freeBlocks;
		std::vector<Buffer> staging;
		std::vector<std::vector<ArenaAllocation>> pending;
		vk::DeviceSize stagingHead = 0;
		u32 frame = 0;
	};
}