#pragma once

#include "device.hpp"

#include <vector>

namespace Core {
	class Buffer {
	public:
		Buffer(Device& device, vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties);
		~Buffer() = default;

		Buffer(const Buffer&) = delete;
		Buffer& operator=(const Buffer&) = delete;
		Buffer(Buffer&&) noexcept = default;
		Buffer& operator=(Buffer&&) noexcept = default;

		void  map();                     
		void  unmap();
		void  write(const void* data, vk::DeviceSize size, vk::DeviceSize offset = 0);
		[[nodiscard]] void* getMapped() const { return mapped; }

		// --- accessors ---
		[[nodiscard]] vk::raii::Buffer& getBuffer() { return buffer; }
		[[nodiscard]] const vk::raii::Buffer& getBuffer() const { return buffer; }
		[[nodiscard]] vk::DeviceSize getSize() const { return size; }
		[[nodiscard]] vk::DescriptorBufferInfo getDescriptorInfo() const {
			return { .buffer = *buffer, .offset = 0, .range = size };
		}

		[[nodiscard]] static Buffer createDeviceLocal(Device& device, const void* data, vk::DeviceSize size, vk::BufferUsageFlags usage);

		template <typename T>
		[[nodiscard]] static Buffer createVertexBuffer(Device& device, const std::vector<T>& vertices) {
			return createDeviceLocal(device, vertices.data(), sizeof(T) * vertices.size(), vk::BufferUsageFlagBits::eVertexBuffer);
		}

		template <typename T>
		[[nodiscard]] static Buffer createIndexBuffer(Device& device, const std::vector<T>& indices) {
			return createDeviceLocal(device, indices.data(), sizeof(T) * indices.size(), vk::BufferUsageFlagBits::eIndexBuffer);
		}

		[[nodiscard]] static Buffer createUniform(Device& device, vk::DeviceSize size);

	private:
		vk::raii::DeviceMemory memory = nullptr;  
		vk::raii::Buffer buffer = nullptr;
		vk::DeviceSize size = 0;
		void* mapped = nullptr;
	};
}