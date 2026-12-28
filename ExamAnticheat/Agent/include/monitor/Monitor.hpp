#pragma once
class Monitor {
public:
	virtual ~Monitor() = default;

	virtual void start() = 0;
	virtual void stop() = 0;
};