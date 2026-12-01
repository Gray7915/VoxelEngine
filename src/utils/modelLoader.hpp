#pragma once
#define TINYOBJLOADER_DISABLE_FAST_FLOAT
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#include "utils/vulkan_common.hpp"
#include "utils/vertex.hpp"
#include <cstring>

class ModelLoader
{
public:
	static void loadModel(std::string modelPath, std::vector<Core::Vertex> &vertices, std::vector<u32> &indices)
	{
		tinyobj::attrib_t attrib;
		std::vector<tinyobj::shape_t> shapes;
		std::vector<tinyobj::material_t> materials;
		std::string warn, err;

		if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, modelPath.c_str()))
		{
			throw std::runtime_error(warn + err);
		}

		for (const auto &shape : shapes)
		{
			for (const auto &index : shape.mesh.indices)
			{
				Core::Vertex vertex{};

				vertex.pos = {
					attrib.vertices[3 * index.vertex_index + 0],
					attrib.vertices[3 * index.vertex_index + 1],
					attrib.vertices[3 * index.vertex_index + 2]};

				vertex.texCoord = {
					attrib.texcoords[2 * index.texcoord_index + 0],
					1.0f - attrib.texcoords[2 * index.texcoord_index + 1]};

				vertex.color = {1.0f, 1.0f, 1.0f};

				vertices.push_back(vertex);
				indices.push_back(static_cast<u32>(indices.size()));
			}
		}
	}

private:
};