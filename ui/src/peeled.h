#pragma once
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <string>

namespace peeled
{
	inline constexpr char versionMarker[] = "-peeled.";
	inline bool isVersion(const std::string& version) { return version.find("-peeled.v") != std::string::npos; }
	inline std::string versionTag(const std::string& version)
	{
		const size_t marker = version.find(versionMarker);
		return marker == std::string::npos
			? (version.empty() ? std::string("dev") : version)
			: version.substr(marker + sizeof(versionMarker) - 1);
	}
	inline std::string release(const std::string& version) { return "PeeledOS " + versionTag(version); }

	inline std::string boardId()
	{
		if (const char* board = std::getenv("BANANA_BOARD")) return board;
		std::string board;
		std::ifstream("/etc/banana/board") >> board;
		return board;
	}
	inline constexpr uint32_t cream = 0xffffefc6u, creamShade = 0xffffe6adu, gold = 0xffffcc24u;

	inline bool plusPanels(int width, int height)
	{
		return (width == 1024 && height == 768) ||
		       (width == 640 && height == 480 && boardId() == "rgds-plus");
	}
}
