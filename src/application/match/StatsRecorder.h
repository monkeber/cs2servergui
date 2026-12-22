#pragma once

#include "LogSinks.h"
#include "LogSource.h"

#include <QObject>

#include <memory>
#include <string>

//! Composition root of match log recording. Passes the log of the game server to the log sinks,
//! one of which writes it to `matches/` next to the executable. Moves received logs to the main
//! thread and keeps failures away from the rest of the app.
class MatchStatsRecorder : public QObject
{
public:
	explicit MatchStatsRecorder(QObject* parent = nullptr);

	//! Game server start parameters that enable recording, empty when recording is disabled.
	std::string ServerStartParams() const;
	//! Ends the log session, for when the game server starts or stops.
	void ResetSession();

private:
	LogSinks m_sinks;
	//! Declared last so it stops before the components it feeds are destroyed.
	std::unique_ptr<MatchLogSource> m_source;
};
