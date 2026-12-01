#include "Area.hpp"
#include "rendering/device.hpp"

namespace World
{
	Area::~Area() = default;

	Area::Area(Core::Device &Device) : device(Device)
	{
	}

	void Area::updateArea(){

	}
}