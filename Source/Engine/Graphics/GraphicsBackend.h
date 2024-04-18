#pragma once

class GraphicsBackend
{
public:
	virtual bool init() = 0;
	virtual ~GraphicsBackend() = default;
protected:
};