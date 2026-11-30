#pragma once

#include "device.hpp"

#include <vector>

namespace Core {

	// Move-only RAII wrapper around a vk::raii::Buffer + its DeviceMemory (+ optional persistent mapping).
	//
	// A buffer holds `instanceCount` instances of `instanceSize` bytes each. Every instance is padded up to
	// `minOffsetAlignment` (e.g. minUniformBufferOffsetAlignment), so instance i lives at i * alignmentSize.
	// A plain single buffer is just instanceCount = 1.
	class Buffer {
	public:
		Buffer(Device& device,
			   vk::DeviceSize instanceSize,
			   u32 instanceCount,
			   vk::BufferUsageFlags usage,
			   vk::MemoryPropertyFlags properties,
			   vk::DeviceSize minOffsetAlignment = 1);
		~Buffer() = default;

		Buffer(const Buffer&) = delete;
		Buffer& operator=(const Buffer&) = delete;
		Buffer(Buffer&&) noexcept = default;
		Buffer& operator=(Buffer&&) noexcept = default;

		// --- host access (only valid for host-visible memory) ---
		void map(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);   // no-op if already mapped
		void unmap();

		// Copies into the mapped region. size == vk::WholeSize writes from `offset` to the end of the buffer.
		void write(const void* data, vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);
		void writeToIndex(const void* data, u32 index);   // writes instanceSize bytes at index * alignmentSize

		// Only needed for memory that is NOT host-coherent.
		// Non-whole ranges must be multiples of the device's nonCoherentAtomSize.
		void flush(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);
		void flushIndex(u32 index);
		void invalidate(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);
		void invalidateIndex(u32 index);

		// --- descriptors ---
		[[nodiscard]] vk::DescriptorBufferInfo getDescriptorInfo(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0) const;
		[[nodiscard]] vk::DescriptorBufferInfo getDescriptorInfoForIndex(u32 index) const;

		// --- accessors ---
		[[nodiscard]] vk::raii::Buffer&       getBuffer()       { return buffer; }
		[[nodiscard]] const vk::raii::Buffer& getBuffer() const { return buffer; }
		[[nodiscard]] void*          getMapped() const        { return mapped; }
		[[nodiscard]] vk::DeviceSize getSize() const          { return bufferSize; }       // total bytes
		[[nodiscard]] vk::DeviceSize getInstanceSize() const  { return instanceSize; }
		[[nodiscard]] vk::DeviceSize getAlignmentSize() const { return alignmentSize; }    // padded size of one instance
		[[nodiscard]] u32            getInstanceCount() const { return instanceCount; }

		// --- factories ---

		// Uploads `data` into a new DEVICE_LOCAL buffer through a temporary staging buffer.
		// `usage` should NOT include eTransferDst; it is added for you.
		[[nodiscard]] static Buffer createDeviceLocal(Device& device, const void* data, vk::DeviceSize size, vk::BufferUsageFlags usage);

		template <typename T>
		[[nodiscard]] static Buffer createVertexBuffer(Device& device, const std::vector<T>& vertices) {
			return createDeviceLocal(device, vertices.data(), sizeof(T) * vertices.size(), vk::BufferUsageFlagBits::eVertexBuffer);
		}

		// Remember to bind with vk::IndexType::eUint16 / eUint32 to match T.
		template <typename T>
		[[nodiscard]] static Buffer createIndexBuffer(Device& device, const std::vector<T>& indices) {
			return createDeviceLocal(device, indices.data(), sizeof(T) * indices.size(), vk::BufferUsageFlagBits::eIndexBuffer);
		}

		// Host-visible, host-coherent, persistently mapped uniform buffer holding `instanceCount` instances,
		// each padded to the device's minUniformBufferOffsetAlignment.
		[[nodiscard]] static Buffer createUniform(Device& device, vk::DeviceSize instanceSize, u32 instanceCount = 1);

	private:
		// Rounds instanceSize up to a multiple of minOffsetAlignment (which Vulkan guarantees is a power of two).
		static vk::DeviceSize computeAlignment(vk::DeviceSize instanceSize, vk::DeviceSize minOffsetAlignment);
		vk::MappedMemoryRange makeRange(vk::DeviceSize size, vk::DeviceSize offset) const;

		const vk::raii::Device* rdevice;           // not owned; needed for flush/invalidate (a pointer keeps the class movable)

		vk::raii::DeviceMemory memory = nullptr;   // declared first so the buffer is destroyed before its memory is freed
		vk::raii::Buffer buffer = nullptr;

		void* mapped = nullptr;
		vk::DeviceSize bufferSize = 0;
		vk::DeviceSize instanceSize = 0;
		vk::DeviceSize alignmentSize = 0;
		u32 instanceCount = 0;
	};
}