#include "app.hpp"
#include <iostream>

int main() {
	try {
		Core::App app;
		app.run();
	}
	catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}