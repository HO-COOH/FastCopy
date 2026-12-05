#pragma once
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Windows.Foundation.h>

class SpeedGraphData
{
	constexpr static uint64_t InitialMax = 1024 * 1024;

	winrt::Microsoft::UI::Xaml::Media::PointCollection m_points{ nullptr };
	winrt::Windows::Foundation::Size m_graphSize{};
	uint64_t m_total{};
	uint64_t m_currentMax = InitialMax;
	float m_lastX{}; //optimization when the last added points overlapped to the same pixel as the current point
	double m_currentPercent{};

	constexpr float getX(uint64_t progressBytes)
	{
		return m_graphSize.Width * (static_cast<float>(progressBytes) / m_total);
	}

	constexpr float getY(uint64_t speed)
	{
		return m_graphSize.Height * (1.0f - static_cast<float>(speed) / InitialMax);
	}

public:
	struct SetSpeedResult
	{
		bool scaleChanged = false;
		bool needAnimation = false;
	};

	[[nodiscard]] SetSpeedResult SetSpeed(double percent, uint64_t speed);

	[[nodiscard]] constexpr float GetRatio() const noexcept
	{
		return static_cast<float>(InitialMax) / m_currentMax;
	}

	[[nodiscard]] winrt::Microsoft::UI::Xaml::Media::PointCollection& Points();

	[[nodiscard]] constexpr float Height() const noexcept
	{
		return m_graphSize.Height;
	}

	constexpr void NewSize(winrt::Windows::Foundation::Size size)
	{
		m_graphSize = size;
	}

	[[nodiscard]] winrt::Windows::Foundation::Point GetLastPoint() const
	{
		return m_points.GetAt(m_points.Size() - 2);
	}
};
