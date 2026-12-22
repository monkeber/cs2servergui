#pragma once

#include "LogSink.h"

#include <memory>
#include <string_view>
#include <vector>

//! Forwards the log to every added sink. A sink that fails does not keep the others from getting
//! the log.
class LogSinks
{
public:
	void Add(std::unique_ptr<LogSink> sink);

	void WriteChunk(std::string_view chunk);
	void EndSession();

private:
	struct Entry
	{
		std::unique_ptr<LogSink> m_sink;
		//! Whether the current streak of failures of this sink is already in the app log.
		bool m_hasReportedFailure{ false };
	};

	std::vector<Entry> m_entries;
};
