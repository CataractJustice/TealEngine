#include "ShaderSource.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace TealEngine
{
	namespace
	{
		std::string formatPath(const std::filesystem::path& path)
		{
			return path.string();
		}

		std::filesystem::path normalizedPath(const std::filesystem::path& path)
		{
			std::error_code error;
			std::filesystem::path result = std::filesystem::weakly_canonical(path, error);
			if (error)
				return std::filesystem::absolute(path).lexically_normal();
			return result;
		}

		bool parseInclude(const std::string& line, std::string& includePath)
		{
			const std::size_t first = line.find_first_not_of(" \t\r");
			if (first == std::string::npos || line[first] != '#')
				return false;

			std::size_t directive = line.find_first_not_of(" \t", first + 1);
			if (directive == std::string::npos || line.compare(directive, 7, "include") != 0)
				return false;

			const std::size_t afterDirective = directive + 7;
			if (afterDirective < line.size() &&
				line[afterDirective] != ' ' && line[afterDirective] != '\t' &&
				line[afterDirective] != '"')
				return false;

			std::size_t quote = line.find_first_not_of(" \t", afterDirective);
			if (quote == std::string::npos || line[quote] != '"')
				throw std::runtime_error("Shader include must use a quoted relative path: " + line);

			const std::size_t closingQuote = line.find('"', quote + 1);
			if (closingQuote == std::string::npos || closingQuote == quote + 1)
				throw std::runtime_error("Malformed shader include: " + line);

			const std::string trailing = line.substr(closingQuote + 1);
			const std::size_t trailingContent = trailing.find_first_not_of(" \t\r");
			if (trailingContent != std::string::npos &&
				trailing.compare(trailingContent, 2, "//") != 0)
				throw std::runtime_error("Unexpected text after shader include: " + line);

			includePath = line.substr(quote + 1, closingQuote - quote - 1);
			return true;
		}

		std::string expandShaderSource(
			const std::filesystem::path& path,
			std::vector<std::filesystem::path>& includeStack)
		{
			const std::filesystem::path resolvedPath = normalizedPath(path);
			for (const std::filesystem::path& includedPath : includeStack)
			{
				if (includedPath == resolvedPath)
					throw std::runtime_error("Circular shader include: " + formatPath(resolvedPath));
			}

			std::ifstream file(resolvedPath);
			if (!file)
				throw std::runtime_error("Unable to open shader source: " + formatPath(resolvedPath));

			includeStack.push_back(resolvedPath);
			std::ostringstream source;
			std::string line;
			std::size_t lineNumber = 0;
			try
			{
				while (std::getline(file, line))
				{
					++lineNumber;
					std::string includePath;
					if (parseInclude(line, includePath))
					{
						try
						{
							source << expandShaderSource(
								resolvedPath.parent_path() / includePath,
								includeStack
							);
						}
						catch (const std::exception& error)
						{
							throw std::runtime_error(
								formatPath(resolvedPath) + ":" + std::to_string(lineNumber)
								+ ": " + error.what()
							);
						}
					}
					else
					{
						source << line << '\n';
					}
				}
			}
			catch (...)
			{
				includeStack.pop_back();
				throw;
			}

			includeStack.pop_back();
			if (file.bad())
				throw std::runtime_error("Error reading shader source: " + formatPath(resolvedPath));
			return source.str();
		}
	}

	std::string loadShaderSource(const std::filesystem::path& path)
	{
		std::vector<std::filesystem::path> includeStack;
		return expandShaderSource(path, includeStack);
	}
}
