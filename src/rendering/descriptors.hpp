#pragma once

#include "device.hpp"
#include "buffer.hpp"
#include "texture.hpp"
#include "utils/vertex.hpp"   // UniformBufferObject

#include <vector>

namespace Core {

	// Owns everything for the per-frame shader resources:
	//   - the descriptor set layout:
	//        binding 0 = uniform buffer          (vertex stage)
	//        binding 1 = combined image sampler  (fragment stage)
	//   - one persistently-mapped uniform Buffer per frame in flight
	//   - the descriptor pool and one descriptor set per frame in flight
	//     (each already pointing at its uniform buffer and at the texture)
	//
	// The Texture is NOT owned: it must outlive this object (declare it before Descriptors in App).
	class Descriptors {
	public:
		Descriptors(Device& device, u32 framesInFlight, const Texture& texture);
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
		void createSets(const Texture& texture);

		Device& device;
		u32 framesInFlight;

		// Declaration order = destruction order reversed: sets are freed before the pool, pool before the layout.
		vk::raii::DescriptorSetLayout setLayout = nullptr;
		std::vector<Buffer> uniformBuffers;
		vk::raii::DescriptorPool pool = nullptr;
		std::vector<vk::raii::DescriptorSet> sets;
	};
}