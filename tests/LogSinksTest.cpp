#include "gtest/gtest.h"

#include <match/LogSinks.h>

#include <stdexcept>
#include <string>

namespace
{

struct Received
{
	std::string m_log;
	int m_endedSessions{ 0 };
};

class FakeSink : public LogSink
{
public:
	FakeSink(Received& received, bool fails)
		: m_received{ received }
		, m_fails{ fails }
	{
	}

	void WriteChunk(std::string_view chunk) override
	{
		m_received.m_log += chunk;
		Fail();
	}

	void EndSession() override
	{
		++m_received.m_endedSessions;
		Fail();
	}

private:
	void Fail() const
	{
		if (m_fails)
		{
			throw std::runtime_error{ "sink failed" };
		}
	}

	Received& m_received;
	const bool m_fails;
};

}	 // namespace

TEST(LogSinksTest, EverySinkGetsTheLogAndSessionEnds)
{
	Received first;
	Received second;
	LogSinks sinks;
	sinks.Add(std::make_unique<FakeSink>(first, false));
	sinks.Add(std::make_unique<FakeSink>(second, false));

	sinks.WriteChunk("one ");
	sinks.WriteChunk("two");
	sinks.EndSession();

	EXPECT_EQ(first.m_log, "one two");
	EXPECT_EQ(second.m_log, "one two");
	EXPECT_EQ(first.m_endedSessions, 1);
	EXPECT_EQ(second.m_endedSessions, 1);
}

TEST(LogSinksTest, FailingSinkDoesNotAffectTheOthers)
{
	Received failing;
	Received working;
	LogSinks sinks;
	sinks.Add(std::make_unique<FakeSink>(failing, true));
	sinks.Add(std::make_unique<FakeSink>(working, false));

	EXPECT_NO_THROW(sinks.WriteChunk("one "));
	EXPECT_NO_THROW(sinks.EndSession());
	EXPECT_NO_THROW(sinks.WriteChunk("two"));

	EXPECT_EQ(working.m_log, "one two");
	EXPECT_EQ(working.m_endedSessions, 1);
	// A failure does not remove the sink, it gets the next chunk again.
	EXPECT_EQ(failing.m_log, "one two");
}
