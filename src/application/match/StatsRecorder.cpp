#include "StatsRecorder.h"

#include "Guard.h"
#include "HttpLogReceiver.h"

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
		m_rawLog = std::make_unique<RawLogWriter>(std::filesystem::path{ appDirectory } / "matches");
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
					HandleLog(chunk);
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
	RunGuarded("session reset", m_hasReportedFailure, [this] {
		if (m_rawLog)
		{
			m_rawLog->EndSession();
		}
	});
}

void MatchStatsRecorder::HandleLog(const std::string& chunk)
{
	RunGuarded("log handling", m_hasReportedFailure, [&] {
		if (!m_rawLog)
		{
			return;
		}

		const auto previousPath{ m_rawLog->FilePath() };
		m_rawLog->WriteChunk(chunk);
		if (m_rawLog->FilePath() != previousPath)
		{
			qInfo("Match logs are written to %s", m_rawLog->FilePath().string().c_str());
		}
	});
}
