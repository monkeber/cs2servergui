#include "RawLogWriter.h"

#include <QtLogging>

#include <format>
#include <stdexcept>

RawLogWriter::RawLogWriter(const std::filesystem::path& directory)
	: m_directory{ directory }
{
	std::filesystem::create_directories(m_directory);
}

const std::filesystem::path& RawLogWriter::FilePath() const
{
	return m_filePath;
}

void RawLogWriter::EndSession()
{
	m_file.close();
	m_file.clear();
}

void RawLogWriter::WriteChunk(std::string_view chunk)
{
	if (!m_file.is_open())
	{
		OpenFile();
	}

	m_file << chunk;
	m_file.flush();
	CheckStream();
}

void RawLogWriter::OpenFile()
{
	auto filePath{ RecentLogPath() };
	if (filePath.empty())
	{
		filePath = NewLogPath();
	}

	m_file.clear();
	m_file.open(filePath, std::ios::binary | std::ios::app);
	if (!m_file)
	{
		throw std::runtime_error{ std::format("Cannot open {}", filePath.string()) };
	}
	if (filePath != m_filePath)
	{
		m_filePath = std::move(filePath);
		qInfo("Match logs are written to %s", m_filePath.string().c_str());
	}
}

//! The most recently written log, if it was written within the reuse window, empty otherwise.
std::filesystem::path RawLogWriter::RecentLogPath() const
{
	std::filesystem::path newest;
	auto newestTime{ std::filesystem::file_time_type::clock::now() - kReuseWindow };
	for (const auto& entry : std::filesystem::directory_iterator{ m_directory })
	{
		if (entry.is_regular_file() && entry.path().extension() == ".log"
			&& entry.last_write_time() > newestTime)
		{
			newest = entry.path();
			newestTime = entry.last_write_time();
		}
	}
	return newest;
}

std::filesystem::path RawLogWriter::NewLogPath() const
{
	const auto now{ std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now()) };
	const auto baseName{ std::format("{:%Y%m%d_%H%M%S}_utc", now) };

	// Two files can start within the same second.
	auto filePath{ m_directory / (baseName + ".log") };
	for (int suffix{ 2 }; std::filesystem::exists(filePath); ++suffix)
	{
		filePath = m_directory / std::format("{}_{}.log", baseName, suffix);
	}
	return filePath;
}

//! A stream that went bad (disk full, file removed) only sets a flag, make it visible.
void RawLogWriter::CheckStream() const
{
	if (!m_file)
	{
		throw std::runtime_error{ std::format("Cannot write to {}", m_filePath.string()) };
	}
}
