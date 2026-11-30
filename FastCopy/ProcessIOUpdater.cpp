#include "pch.h"
#include "ProcessIOUpdater.h"

void ProcessIOUpdater::Stop()
{
	if (m_timer)
		m_timer.Stop();
}

ProcessIOUpdater::~ProcessIOUpdater()
{
	Stop();
}