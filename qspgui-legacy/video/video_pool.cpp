// Copyright (C) 2001-2025 Val Argunov (byte AT qsp DOT org)
/*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software
* Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
*/

#include "video_pool.h"
#include <wx/app.h>
#include <wx/filefn.h>
#include <wx/log.h>
#include <map>
#include <tuple>

namespace
{
    class PlayerPool
    {
    public:
        std::unique_ptr<VideoPlayer> Acquire(const QSPVideo::PlayerKey &key)
        {
            const auto it = m_released.find(key);
            if (it == m_released.end()) return nullptr;
            std::unique_ptr<VideoPlayer> player = std::move(it->second);
            m_released.erase(it);
            return player;
        }

        void Release(const QSPVideo::PlayerKey &key, std::unique_ptr<VideoPlayer> player)
        {
            m_released.emplace(key, std::move(player));
            if (!m_isPurgeScheduled && wxTheApp)
            {
                m_isPurgeScheduled = true;
                wxTheApp->CallAfter([this] { Purge(); });
            }
        }

        void Purge()
        {
            m_isPurgeScheduled = false;
            m_released.clear();
        }

        // Pages are rebuilt often, so don't try to open the same broken file over and over
        [[nodiscard]] bool HasFailed(const wxString &path) const
        {
            const auto it = m_failed.find(path);
            return it != m_failed.end() && it->second == wxFileModificationTime(path);
        }

        void SetFailed(const wxString &path)
        {
            m_failed[path] = wxFileModificationTime(path);
        }

    private:
        std::multimap<QSPVideo::PlayerKey, std::unique_ptr<VideoPlayer>> m_released;
        std::map<wxString, time_t> m_failed;
        bool m_isPurgeScheduled{false};
    };

    PlayerPool pool;
}

bool QSPVideo::PlayerKey::operator<(const PlayerKey &other) const
{
    return std::tie(owner, path, toPlay, toLoop) < std::tie(other.owner, other.path, other.toPlay, other.toLoop);
}

std::unique_ptr<VideoPlayer> QSPVideo::GetPlayer(const PlayerKey &key)
{
    if (key.path.IsEmpty()) return nullptr;
    std::unique_ptr<VideoPlayer> player = pool.Acquire(key);
    if (!player && !pool.HasFailed(key.path))
    {
        wxString error;
        player = VideoPlayer::Create(key.path, key.toPlay, key.toLoop, error);
        if (!player)
        {
            pool.SetFailed(key.path);
            wxLogDebug("Can't play \"%s\": %s", key.path, error);
        }
    }
    return player;
}

void QSPVideo::ReleasePlayer(const PlayerKey &key, std::unique_ptr<VideoPlayer> player)
{
    if (player) pool.Release(key, std::move(player));
}

void QSPVideo::SetOverallVolume(const float volume)
{
    VideoPlayer::SetOverallVolume(volume);
}

void QSPVideo::ReleasePlayers()
{
    pool.Purge();
}
