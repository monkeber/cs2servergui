#pragma once

#include "LogSink.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string_view>

//! Appends every received log chunk unchanged to one file per server session, so the file is a
//! byte-exact copy of what the game server sent.
//!
//! A session continues in the newest log if that was written shortly before, so that a quick server
//! or app restart does not cut the log. The file is picked when the first chunk arrives.
class RawLogWriter : public LogSink
{
public:
	static constexpr std::chrono::minutes kReuseWindow{ 10 };

	//! Creates the directory if needed.
	explicit RawLogWriter(const std::filesystem::path& directory);

	//! The file of the last written chunk, empty before the first one.
	const std::filesystem::path& FilePath() const;

	//! Closes the current file, the next chunk picks the file again.
	void EndSession() override;

	//! Throws if the file cannot be opened or written.
	void WriteChunk(std::string_view chunk) override;

private:
	void OpenFile();
	std::filesystem::path RecentLogPath() const;
	std::filesystem::path NewLogPath() const;
	void CheckStream() const;

private:
	std::filesystem::path m_directory;
	std::filesystem::path m_filePath;
	std::ofstream m_file;
};
