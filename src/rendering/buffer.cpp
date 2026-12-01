#include "buffer.hpp"

#include <cstring>
#include <stdexcept>

namespace Core {

	vk::DeviceSize Buffer::computeAlignment(vk::DeviceSize instanceSize, vk::DeviceSize minOffsetAlignment)
	{
		if (minOffsetAlignment > 0)
		{
			return (instanceSize + minOffsetAlignment - 1) & ~(minOffsetAlignment - 1);
		}
		return instanceSize;
	}

	Buffer::Buffer(Device& device,
				   vk::DeviceSize instanceSize,
				   u32 instanceCount,
				   vk::BufferUsageFlags usage,
				   vk::MemoryPropertyFlags properties,
				   vk::DeviceSize minOffsetAlignment) :
		rdevice{ &device.getDevice() },
		instanceSize{ instanceSize },
		instanceCount{ instanceCount } {
		if (instanceSize == 0 || instanceCount == 0) {
			throw std::runtime_error("Buffer: instanceSize and instanceCount must be greater than zero");
		}
		alignmentSize = computeAlignment(instanceSize, minOffsetAlignment);
		bufferSize = alignmentSize * instanceCount;

		auto [newBuffer, newMemory] = device.createBuffer(bufferSize, usage, properties);
		buffer = std::move(newBuffer);
		memory = std::move(newMemory);
	}

	void Buffer::map(vk::DeviceSize size, vk::DeviceSize offset) {
		if (mapped) return;
		mapped = memory.mapMemory(offset, size);
	}

	void Buffer::unmap() {
		if (!mapped) return;
		memory.unmapMemory();
		mapped = nullptr;
	}

	void Buffer::write(const void* data, vk::DeviceSize size, vk::DeviceSize offset) {
		if (!mapped) {
			throw std::runtime_error("Buffer::write: buffer is not mapped (call map() on a host-visible buffer first)");
		}
		if (size == vk::WholeSize) {
			size = bufferSize - offset;
		}
		if (offset + size > bufferSize) {
			throw std::runtime_error("Buffer::write: write exceeds buffer size");
		}
		std::memcpy(static_cast<char*>(mapped) + offset, data, static_cast<size_t>(size));
	}

	void Buffer::writeToIndex(const void* data, u32 index) {
		if (index >= instanceCount) {
			throw std::runtime_error("Buffer::writeToIndex: index out of range");
		}
		write(data, instanceSize, index * alignmentSize);
	}

	vk::MappedMemoryRange Buffer::makeRange(vk::DeviceSize size, vk::DeviceSize offset) const {
		return { .memory = *memory, .offset = offset, .size = size };
	}

	void Buffer::flush(vk::DeviceSize size, vk::DeviceSize offset) {
		rdevice->flushMappedMemoryRanges(makeRange(size, offset));
	}

	void Buffer::flushIndex(u32 index) {
		flush(alignmentSize, index * alignmentSize);
	}

	void Buffer::invalidate(vk::DeviceSize size, vk::DeviceSize offset) {
		rdevice->invalidateMappedMemoryRanges(makeRange(size, offset));
	}

	void Buffer::invalidateIndex(u32 index) {
		invalidate(alignmentSize, index * alignmentSize);
	}

	vk::DescriptorBufferInfo Buffer::getDescriptorInfo(vk::DeviceSize size, vk::DeviceSize offset) const {
		return { .buffer = *buffer, .offset = offset, .range = size };
	}

	vk::DescriptorBufferInfo Buffer::getDescriptorInfoForIndex(u32 index) const {
		return getDescriptorInfo(alignmentSize, index * alignmentSize);
	}

	Buffer Buffer::createDeviceLocal(Device& device, const void* data, vk::DeviceSize size, vk::BufferUsageFlags usage) {
		// 1. Host-visible staging buffer holding the data
		Buffer staging(device, size, 1,
			vk::BufferUsageFlagBits::eTransferSrc,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
		staging.map();
		staging.write(data, size);
		staging.unmap();

		// 2. Device-local destination
		Buffer result(device, size, 1,
			usage | vk::BufferUsageFlagBits::eTransferDst,
			vk::MemoryPropertyFlagBits::eDeviceLocal);

		// 3. Copy (Device::copyBuffer submits and waits idle, so staging can be destroyed safely afterwards)
		device.copyBuffer(staging.getBuffer(), result.getBuffer(), size);
		return result;
	}

	Buffer Buffer::createUniform(Device& device, vk::DeviceSize instanceSize, u32 instanceCount) {
		const vk::DeviceSize minAlignment =
			device.getPhysicalDevice().getProperties().limits.minUniformBufferOffsetAlignment;

		Buffer result(device, instanceSize, instanceCount,
			vk::BufferUsageFlagBits::eUniformBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			minAlignment);
		result.map();
		return result;
	}
}