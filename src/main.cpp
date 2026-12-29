#include <iostream>
#include <exception>
#include <cstdlib>

#include "App.hpp"
#include "util/Env.hpp"
#include "util/ThreadPool.hpp"
#include "util/log.hpp"

int parse_args(int argc, char **argv) {
	if (argc <= 0) {
		return 0;
	}
	if (strcmp(argv[0], "-v") == 0) {
		util::g_log_flags |= util::Importance::DEBUG | util::Importance::INFO;
		return 1;
	} else if (strcmp(argv[0], "-vv") == 0) {
		util::g_log_flags |= util::Importance::DEBUG | util::Importance::INFO | util::Importance::TRACE | util::Importance::MEMORY;
		return 1;
	} else {
		log_fatal_error("Unknown arg: {}", argv[0]);
		log_fatal_error() << "Unknown arg: " << argv[0] << std::endl;
		return 1;
	}
}

int main(int argc, char **argv) {
	//TODO: sig handler shutdown for thread pool
	int i = 1;
	while (i < argc) {
		i += parse_args(argc - i, argv + i);
	}

	try {
		util::Env::setup(argc, argv);
		auto app = App::create("Kaleidoscope");

		if (app == nullptr) {
			return EXIT_FAILURE;
		}

		app->main_loop();
	} catch (const std::exception& e) {
		std::cerr << e.what() << std::endl;
		ThreadPool::DEFAULT.shutdown();
		return EXIT_FAILURE;
	}

	ThreadPool::DEFAULT.shutdown();
	return EXIT_SUCCESS;
}
