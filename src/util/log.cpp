#include <ostream>
#include <string>

#include "log.hpp"
#include "NullStream.hpp"
#include "util/Util.hpp"

namespace util {
	uint8_t g_log_flags = DEBUG | WARNING | ERROR | FATAL_ERROR;
}

