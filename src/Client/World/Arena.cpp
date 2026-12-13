#include "Arena.hpp"

namespace Core
{
	Arena::Arena(Device &device, vk::DeviceSize capacity, vk::DeviceSize stagingPerFrame, u32 framesInFlight) : arena(device, capacity, 1, vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst,
																													  vk::MemoryPropertyFlagBits::eDeviceLocal),
																												pending(framesInFlight)
	{
		freeBlocks.emplace(0, capacity);

		staging.reserve(framesInFlight);
		for (u32 i = 0; i < framesInFlight; ++i)
		{
			staging.emplace_back(device, stagingPerFrame, 1,
								 vk::BufferUsageFlagBits::eTransferSrc,
								 vk::MemoryPropertyFlagBits::eHostVisible |
									 vk::MemoryPropertyFlagBits::eHostCoherent);
			staging.back().map();
		}
	}

	void Arena::beginFrame(u32 frameIndex)
	{
		frame = frameIndex;
		stagingHead = 0; // bump arena reset: the GPU is done with this staging buffer

		for (const ArenaAllocation &allocation : pending[frame])
			release(allocation);
		pending[frame].clear();
	}

	std::optional<ArenaAllocation> Arena::upload(const vk::raii::CommandBuffer &cmd,
												 const void *data,
												 vk::DeviceSize size,
												 vk::DeviceSize alignment)
	{
		assert(alignment != 0);
		if (size == 0)
			return std::nullopt; // empty chunk: nothing to draw

		// Check staging first so a failure doesn't leak arena space.
		Buffer &stage = staging[frame];
		if (size > stage.getSize() - stagingHead)
			return std::nullopt;

		const auto offset = allocate(size, alignment);
		if (!offset)
			return std::nullopt;

		stage.write(data, size, stagingHead);
		cmd.copyBuffer(*stage.getBuffer(), *arena.getBuffer(), vk::BufferCopy{.srcOffset = stagingHead, .dstOffset = *offset, .size = size});
		stagingHead += size;

		return ArenaAllocation{*offset, size};
	}

	void Arena::free(const ArenaAllocation &allocation)
	{
		if (allocation.size != 0)
			pending[frame].push_back(allocation);
	}

	void Arena::endUploads(const vk::raii::CommandBuffer &cmd) const
	{
		if (stagingHead == 0)
			return;

		const vk::MemoryBarrier2 barrier{
			.srcStageMask = vk::PipelineStageFlagBits2::eCopy,
			.srcAccessMask = vk::AccessFlagBits2::eTransferWrite,
			.dstStageMask = vk::PipelineStageFlagBits2::eVertexInput,
			.dstAccessMask = vk::AccessFlagBits2::eVertexAttributeRead | vk::AccessFlagBits2::eIndexRead};
		cmd.pipelineBarrier2(vk::DependencyInfo{.memoryBarrierCount = 1, .pMemoryBarriers = &barrier});
	}

	std::optional<vk::DeviceSize> Arena::allocate(vk::DeviceSize size, vk::DeviceSize alignment)
	{
		// First fit. Alignment need not be a power of two (vertex strides often aren't).
		for (auto it = freeBlocks.begin(); it != freeBlocks.end(); ++it)
		{
			const auto [start, length] = *it;
			const vk::DeviceSize aligned = (start + alignment - 1) / alignment * alignment;
			const vk::DeviceSize padding = aligned - start;
			if (padding + size > length)
				continue;

			freeBlocks.erase(it);
			if (padding != 0)
				freeBlocks.emplace(start, padding);
			if (length > padding + size)
				freeBlocks.emplace(aligned + size, length - padding - size);
			return aligned;
		}
		return std::nullopt;
	}

	void Arena::release(ArenaAllocation allocation)
	{
		auto next = freeBlocks.lower_bound(allocation.offset);

		if (next != freeBlocks.end() && allocation.offset + allocation.size == next->first)
		{
			allocation.size += next->second;
			next = freeBlocks.erase(next);
		}
		if (next != freeBlocks.begin())
		{
			auto prev = std::prev(next);
			if (prev->first + prev->second == allocation.offset)
			{
				prev->second += allocation.size;
				return;
			}
		}
		freeBlocks.emplace(allocation.offset, allocation.size);
	}
}