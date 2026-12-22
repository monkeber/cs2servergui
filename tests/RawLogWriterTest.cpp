#include "gtest/gtest.h"

#include <match/RawLogWriter.h>

#include <fstream>
#include <sstream>

namespace
{

class RawLogWriterTest : public testing::Test
{
protected:
	void SetUp() override
	{
		std::filesystem::remove_all(m_directory);
	}

	void TearDown() override
	{
		std::filesystem::remove_all(m_directory);
	}

	// The stream is closed on return, Windows cannot delete files that are still open.
	static std::string Content(const std::filesystem::path& filePath)
	{
		std::ifstream file{ filePath, std::ios::binary };
		std::stringstream content;
		content << file.rdbuf();
		return content.str();
	}

	static void Age(const std::filesystem::path& filePath, std::chrono::minutes age)
	{
		std::filesystem::last_write_time(
			filePath, std::filesystem::file_time_type::clock::now() - age);
	}

	std::size_t FileCount() const
	{
		return static_cast<std::size_t>(
			std::distance(std::filesystem::directory_iterator{ m_directory },
				std::filesystem::directory_iterator{}));
	}

	const std::filesystem::path m_directory{ std::filesystem::temp_directory_path()
		/ "cs2servergui_raw_log_test" };
};

}	 // namespace

TEST_F(RawLogWriterTest, KeepsChunksByteExact)
{
	RawLogWriter writer{ m_directory };
	// A chunk can end in the middle of a line, the next one continues it.
	writer.WriteChunk("line 1\nline 2");
	writer.WriteChunk(" continued\nline 3\n");
	writer.EndSession();

	EXPECT_EQ(Content(writer.FilePath()), "line 1\nline 2 continued\nline 3\n");
}

TEST_F(RawLogWriterTest, CreatesNoFileWithoutLog)
{
	RawLogWriter writer{ m_directory };
	writer.EndSession();

	EXPECT_TRUE(writer.FilePath().empty());
	EXPECT_EQ(FileCount(), 0);
}

TEST_F(RawLogWriterTest, NextSessionReusesRecentlyWrittenLog)
{
	{
		RawLogWriter writer{ m_directory };
		writer.WriteChunk("session 1\n");
	}

	// Like after an app restart.
	RawLogWriter writer{ m_directory };
	writer.WriteChunk("session 2\n");
	writer.EndSession();

	EXPECT_EQ(FileCount(), 1);
	EXPECT_EQ(Content(writer.FilePath()), "session 1\nsession 2\n");
}

TEST_F(RawLogWriterTest, NextSessionStartsNewFileAfterReuseWindow)
{
	RawLogWriter writer{ m_directory };
	writer.WriteChunk("session 1\n");
	const auto first{ writer.FilePath() };
	writer.EndSession();
	Age(first, RawLogWriter::kReuseWindow + std::chrono::minutes{ 1 });

	writer.WriteChunk("session 2\n");
	writer.EndSession();

	EXPECT_NE(writer.FilePath(), first);
	EXPECT_EQ(Content(first), "session 1\n");
	EXPECT_EQ(Content(writer.FilePath()), "session 2\n");
}

TEST_F(RawLogWriterTest, QuietServerDoesNotCutRunningSession)
{
	RawLogWriter writer{ m_directory };
	writer.WriteChunk("before\n");
	const auto first{ writer.FilePath() };
	Age(first, RawLogWriter::kReuseWindow + std::chrono::minutes{ 1 });

	writer.WriteChunk("after\n");
	writer.EndSession();

	EXPECT_EQ(writer.FilePath(), first);
	EXPECT_EQ(Content(first), "before\nafter\n");
}
