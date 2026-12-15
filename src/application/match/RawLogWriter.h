#pragma once

#include <filesystem>
#include <fstream>
#include <string_view>

//! Appends every received log chunk unchanged to one file per match, so the file is a byte-exact
//! copy of what the game server sent.
class RawLogWriter
{
public:
	//! Creates the directory if needed. Throws if the file cannot be opened.
	explicit RawLogWriter(const std::filesystem::path& directory);

	const std::filesystem::path& FilePath() const;

	//! Continues in a new file, for the next match. Does nothing while the current file is empty.
	void StartNewFile();

	void WriteChunk(std::string_view chunk);

private:
	void OpenFile();
	void CheckStream() const;

private:
	std::filesystem::path m_directory;
	std::filesystem::path m_filePath;
	std::ofstream m_file;
	bool m_hasChunks{ false };
};
