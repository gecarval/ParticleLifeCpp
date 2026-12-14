#include "GLFunctions.hpp"

namespace gl {

#define GL_DEFINE_FUNCTION(type, name) type name = nullptr;
GL_FUNCTIONS(GL_DEFINE_FUNCTION)
#undef GL_DEFINE_FUNCTION

static constexpr GLint requiredMajor = 4;
static constexpr GLint requiredMinor = 3;

bool load(Loader loader) noexcept {
	if (loader == nullptr) return false;
	bool complete = true;
#define GL_LOAD_FUNCTION(type, name)                                           \
	name = reinterpret_cast<type>(loader("gl" #name));                         \
	complete = complete && name != nullptr;
	GL_FUNCTIONS(GL_LOAD_FUNCTION)
#undef GL_LOAD_FUNCTION
	if (!complete) return false;

	GLint major = 0;
	GLint minor = 0;
	GetIntegerv(GL_MAJOR_VERSION, &major);
	GetIntegerv(GL_MINOR_VERSION, &minor);
	return major > requiredMajor ||
		   (major == requiredMajor && minor >= requiredMinor);
}

} // namespace gl
