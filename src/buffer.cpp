#include "buffer.hpp"

#include <cstring>
#include <stdexcept>

namespace Core {

	Buffer::Buffer(Device& device, vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties) :
		size{ size } {
		if (size == 0) {
			throw std::runtime_error("Buffer: size must be greater than zero");
		}
		auto [newBuffer, newMemory] = device.createBuffer(size, usage, properties);
		buffer = std::move(newBuffer);
		memory = std::move(newMemory);
	}

	void Buffer::map() {
		if (mapped) return;
		mapped = memory.mapMemory(0, size);
	}

	void Buffer::unmap() {
		if (!mapped) return;
		memory.unmapMemory();
		mapped = nullptr;
	}

	void Buffer::write(const void* data, vk::DeviceSize writeSize, vk::DeviceSize offset) {
		if (!mapped) {
			throw std::runtime_error("Buffer::write: buffer is not mapped (call map() on a host-visible buffer first)");
		}
		if (offset + writeSize > size) {
			throw std::runtime_error("Buffer::write: write exceeds buffer size");
		}
		std::memcpy(static_cast<char*>(mapped) + offset, data, static_cast<size_t>(writeSize));
	}

	Buffer Buffer::createDeviceLocal(Device& device, const void* data, vk::DeviceSize size, vk::BufferUsageFlags usage) {
		Buffer staging(device, size,
			vk::BufferUsageFlagBits::eTransferSrc,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
		staging.map();
		staging.write(data, size);
		staging.unmap();

		Buffer result(device, size,
			usage | vk::BufferUsageFlagBits::eTransferDst,
			vk::MemoryPropertyFlagBits::eDeviceLocal);

		device.copyBuffer(staging.getBuffer(), result.getBuffer(), size);
		return result;
	}

	Buffer Buffer::createUniform(Device& device, vk::DeviceSize size) {
		Buffer result(device, size,
			vk::BufferUsageFlagBits::eUniformBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
		result.map();
		return result;
	}
}