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

    if (m_currentMax == 0 && speed == 0)
        return result;

    //If we don't have progress on this new data point, don't show it on the graph
    if (percent <= m_currentPercent)
        return result;

    m_currentPercent = percent;

    auto const count = m_points.Size();
    float const x = percent / 100.0 * m_graphSize.Width;


    if (m_currentMax < speed)
    {
        m_currentMax = speed;
        result.scaleChanged = true;
    }

    auto const y = getY(speed);

    assert(count != 1);
    switch (count)
    {
        case 0:
            // the polygon starts at the bottom-left corner, followed by the first real point
            m_points.Append({ 0, m_graphSize.Height });
            m_points.Append({ x, y });
			m_lastX = x;
            break;
        case 2:
            // now we can show the graph by adding this data point and the bottom point of the graph so that the polygon end at the axis
            m_points.Append({ x, y });
            m_points.Append({ x, m_graphSize.Height });
            m_lastX = x;
            break;
        default:
            if (x - m_lastX < 1.0f)
            {
                // the new point snaps to the same x-coord as the last point, we simply change its value without adding a new point
                m_points.SetAt(count - 2, { x, y });
				m_points.SetAt(count - 1, { x, m_graphSize.Height });
            }
            else
            {
                // we modify last point (which is the bottom point of the graph) to the new data point, and add a new bottom point
                m_points.SetAt(count - 1, { x, y });
                m_points.Append({ x, m_graphSize.Height });
                m_lastX = x;
            }
            break;
    }

    if (count > 2)
        result.needAnimation = true;

    return result;
}
