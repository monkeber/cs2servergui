#include "LogSinks.h"

#include "Guard.h"

void LogSinks::Add(std::unique_ptr<LogSink> sink)
{
	m_entries.push_back({ std::move(sink) });
}

void LogSinks::WriteChunk(std::string_view chunk)
{
	for (auto& entry : m_entries)
	{
		RunGuarded("log handling", entry.m_hasReportedFailure, [&] {
			entry.m_sink->WriteChunk(chunk);
		});
	}
}

void LogSinks::EndSession()
{
	for (auto& entry : m_entries)
	{
		RunGuarded("session reset", entry.m_hasReportedFailure, [&] {
			entry.m_sink->EndSession();
		});
	}
}
