#include "pch.h"
#include "SpeedGraphData.h"

winrt::Microsoft::UI::Xaml::Media::PointCollection& SpeedGraphData::Points()
{
    if (!m_points)
        m_points = {};
    return m_points;
}

SpeedGraphData::SetSpeedResult SpeedGraphData::SetSpeed(double percent, uint64_t speed)
{
    SetSpeedResult result;

    if (m_graphSize.Width <= 0.0f || m_graphSize.Height <= 0.0f)
        return result;

    //If we don't have progress on this new data point, don't show it on the graph
    if (percent <= m_currentPercent)
        return result;

    if (!m_points)
        m_points = {};

    m_currentPercent = percent;

    float const x = static_cast<float>(percent / 100.0) * m_graphSize.Width;

    if (m_currentMax < speed)
    {
        m_currentMax = speed;
        result.scaleChanged = true;
    }

    auto const y = getY(speed);
    result.lastY = y;

    if (m_pointCount == 0)
    {
        m_points.Append({ 0, m_graphSize.Height }); //start from bottom-left corner
        m_points.Append({ x, y });                  //real data point
        m_points.Append({ x, m_graphSize.Height }); //a vertical line
        m_pointCount = 3;
        m_lastX = x;
    }
    else if (x - m_lastX < 1.0f)
    {
        // the new point snaps to the same x-coord as the last point, we simply change its value without adding a new point
        m_points.SetAt(m_pointCount - 2, { x, y });
        m_points.SetAt(m_pointCount - 1, { x, m_graphSize.Height });
    }
    else
    {
        //modify last point (the bottom-right anchor) to the new data point, and append a new bottom-right anchor
        m_points.SetAt(m_pointCount - 1, { x, y });
        m_points.Append({ x, m_graphSize.Height });
        ++m_pointCount;
        m_lastX = x;
    }

    result.needAnimation = true;
    return result;
}
