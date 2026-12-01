#pragma once
#include "rendering/device.hpp"
#include "utils/types.hpp"

namespace World
{
	class Area
	{
	public:
		static const int MinMaxOffset = 10;

		Area();
		Area(Core::Device &Device);
		~Area();
		Area(const Area &) = delete;
		Area &operator=(const Area &) = delete;

		
		void updateArea();

		vec3 areaCenter;

	private:
		Core::Device &device;
	};
}