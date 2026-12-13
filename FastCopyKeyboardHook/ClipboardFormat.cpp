#include "ClipboardFormat.h"

ClipboardFormat::ClipboardFormat(UINT format) : m_lock{ GetClipboardData(format) }
{
}

ClipboardFormat::operator bool() const
{
    return static_cast<bool>(m_lock);
}

std::byte const* ClipboardFormat::data() const
{
    return static_cast<std::byte const*>(m_lock.get());
}

SIZE_T ClipboardFormat::size() const
{
    return GlobalSize(m_lock.get());
}
