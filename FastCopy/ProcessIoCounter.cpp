#include "pch.h"
#include "ProcessIoCounter.h"
#include "RobocopyProcess.h"

ProcessIoCounter::IOCounterDiff ProcessIoCounter::Update()
{
	auto const now = std::chrono::steady_clock::now();
	auto const nowIo = RobocopyProcess::JobObjectInstance().GetAccountingInfo().IoInfo;

	IOCounterDiff diff
	{
		.read = nowIo.ReadTransferCount - m_prev.ReadTransferCount,
		.write = nowIo.WriteTransferCount - m_prev.WriteTransferCount,
		.duration = now - std::exchange(m_lastUpdate, now)
	};
	m_prev = nowIo;
	return diff;
}
