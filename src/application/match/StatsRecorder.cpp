#include "StatsRecorder.h"

#include "HttpLogReceiver.h"
#include "RawLogWriter.h"

#include <QCoreApplication>
#include <QtLogging>

namespace
{

constexpr std::uint16_t kLogPort{ 27500 };

}	 // namespace

MatchStatsRecorder::MatchStatsRecorder(QObject* parent)
	: QObject{ parent }
{
	try
	{
		const auto appDirectory{ QCoreApplication::applicationDirPath().toStdWString() };
		m_sinks.Add(
			std::make_unique<RawLogWriter>(std::filesystem::path{ appDirectory } / "matches"));
	}
	catch (const std::exception& e)
	{
		qWarning("Match logs are disabled: %s", e.what());
		return;
	}
	catch (...)
	{
		qWarning("Match logs are disabled: unknown error");
		return;
	}

	try
	{
		m_source = std::make_unique<HttpMatchLogReceiver>(kLogPort, [this](std::string chunk) {
			// The source calls us from its own thread, the logs are written on the main one.
			QMetaObject::invokeMethod(
				this,
				[this, chunk = std::move(chunk)] {
					m_sinks.WriteChunk(chunk);
				},
				Qt::QueuedConnection);
		});
	}
	catch (const std::exception& e)
	{
		qWarning("Match log recording is disabled: %s", e.what());
	}
	catch (...)
	{
		qWarning("Match log recording is disabled: unknown error");
	}
}

std::string MatchStatsRecorder::ServerStartParams() const
{
	if (!m_source)
	{
		return {};
	}

	// Damage lines are only logged with this detail level.
	return m_source->ServerStartParams() + " +mp_logdetail 3";
}

void MatchStatsRecorder::ResetSession()
{
	m_sinks.EndSession();
}
