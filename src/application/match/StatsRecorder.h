#pragma once

#include "LogSource.h"
#include "RawLogWriter.h"

#include <QObject>

#include <memory>
#include <string>

//! Composition root of match log recording. Writes the log of the game server to `matches/` next
//! to the executable, one file per server session, byte for byte as it is
//! received. Moves received logs to
//! the main thread and keeps failures away from the rest of the app.
class MatchStatsRecorder : public QObject
{
public:
	explicit MatchStatsRecorder(QObject* parent = nullptr);

	//! Game server start parameters that enable recording, empty when recording is disabled.
	std::string ServerStartParams() const;
	//! Ends the log session, for when the game server starts or stops.
	void ResetSession();

private:
	void HandleLog(const std::string& chunk);

private:
	std::unique_ptr<RawLogWriter> m_rawLog;
	//! Whether the current streak of failures is already in the app log.
	bool m_hasReportedFailure{ false };
	//! Declared last so it stops before the components it feeds are destroyed.
	std::unique_ptr<MatchLogSource> m_source;
};
