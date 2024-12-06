#pragma once

#include <string>
#include <span>
#include <filesystem>

namespace GenericUtils
{
	/* Returns the absolute path of the solution working directory */
	std::string getWorkingDirectoryPath();

	/* Convert a single element to a span */
	template<typename T> std::span<T, 1> elementAsSpan(T elt)
	{
		return std::span<T, 1>{ std::addressof(elt), 1 };
	}
}
