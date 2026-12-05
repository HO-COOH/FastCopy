#include "pch.h"
#include "RobocopyProcessStatus.h"
#include <print>

void RobocopyProcessStatus::DebugSize() const
{
	std::println(
		"{}\\{}: {}",
		m_currentDir.fullPath,
		m_currentFile.name,
		m_currentFile.bytes
	);
}
