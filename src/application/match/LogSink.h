#pragma once

#include <string_view>

//! Takes the log of the game server, for example to keep it in a file.
//!
//! Both calls are made on the main thread, so they must return quickly. They may throw, which does
//! not affect other sinks.
class LogSink
{
public:
	virtual ~LogSink() = default;

	//! Gets every received chunk unchanged, in the order the server sent them.
	virtual void WriteChunk(std::string_view chunk) = 0;

	//! The game server started or stopped.
	virtual void EndSession() = 0;
};
