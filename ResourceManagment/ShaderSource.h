#pragma once

#include <filesystem>
#include <string>

namespace TealEngine
{
	std::string loadShaderSource(const std::filesystem::path& path);
}
