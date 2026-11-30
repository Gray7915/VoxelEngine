#pragma once

#include "device.hpp"
#include "buffer.hpp"
#include "utils/vertex.hpp"   

#include <vector>

namespace Core {

	// Owns everything for the per-frame uniform data:
	//   - the descriptor set layout (binding 0 = UBO, vertex stage)
	//   - one persistently-mapped uniform Buffer per frame in flight
	//   - the descriptor pool and one descriptor set per frame in flight (already pointing at those buffers)
	class Descriptors {
	public:
		Descriptors(Device& device, u32 framesInFlight);
		~Descriptors() = default;

		Descriptors(const Descriptors&) = delete;
		Descriptors& operator=(const Descriptors&) = delete;
		Descriptors(Descriptors&&) = delete;
		Descriptors& operator=(Descriptors&&) = delete;

		// Copies `ubo` into the mapped uniform buffer for this frame in flight.
		void updateUniform(u32 frameIndex, const UniformBufferObject& ubo);

		[[nodiscard]] vk::DescriptorSetLayout getSetLayout() const { return *setLayout; }
		[[nodiscard]] const vk::raii::DescriptorSet& getDescriptorSet(u32 frameIndex) const { return sets[frameIndex]; }

	private:
		void createSetLayout();
		void createUniformBuffers();
		void createPool();
		void createSets();

		Device& device;
		u32 framesInFlight;

		// Declaration order = destruction order reversed: sets are freed before the pool, pool before the layout.
		vk::raii::DescriptorSetLayout setLayout = nullptr;
		std::vector<Buffer> uniformBuffers;
		vk::raii::DescriptorPool pool = nullptr;
		std::vector<vk::raii::DescriptorSet> sets;
	};
}