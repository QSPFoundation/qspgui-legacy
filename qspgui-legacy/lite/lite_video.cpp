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

#include "lite_video.h"
#include "lite_container.h"
#include <litehtml/render_item.h>
#include <cmath>

QSPLiteVideo::QSPLiteVideo(const std::shared_ptr<litehtml::document> &doc, QSPLiteContainer &container,
                           QSPVideo::PlayerKey key, std::unique_ptr<VideoPlayer> player) :
    el_image(doc), m_container(container), m_key(std::move(key)), m_player(std::move(player))
{
}

QSPLiteVideo::~QSPLiteVideo()
{
    QSPVideo::ReleasePlayer(m_key, std::move(m_player));
}

void QSPLiteVideo::compute_styles(const bool recursive)
{
    // Skips el_image, it would load the file as an image
    html_tag::compute_styles(recursive);
}

void QSPLiteVideo::get_content_size(litehtml::size &sz, [[maybe_unused]] const litehtml::pixel_t max_width)
{
    const wxSize size = m_player ? m_player->GetVideoSize() : wxSize();
    sz.width = static_cast<float>(std::max(size.x, 0));
    sz.height = static_cast<float>(std::max(size.y, 0));
}

void QSPLiteVideo::draw(const litehtml::uint_ptr hdc, const litehtml::pixel_t x, const litehtml::pixel_t y,
                        const litehtml::position *clip, const std::shared_ptr<litehtml::render_item> &ri)
{
    html_tag::draw(hdc, x, y, clip, ri);
    if (!m_player) return;

    litehtml::position pos = ri->pos();
    pos.x += x;
    pos.y += y;
    pos.round();
    const float width = static_cast<float>(pos.width), height = static_cast<float>(pos.height);
    if (width <= 0 || height <= 0 || !pos.does_intersect(clip)) return;

    // The worker scales the frames to the device pixels
    const double scale = m_container.GetScale();
    const wxSize targetSize(static_cast<int>(std::lround(width * scale)), static_cast<int>(std::lround(height * scale)));
    if (targetSize != m_targetSize)
    {
        m_targetSize = targetSize;
        m_player->SetTargetSize(targetSize);
    }
    if (const wxBitmap &bitmap = m_player->GetBitmap(); bitmap.IsOk())
        m_container.DrawBitmap(hdc, pos, bitmap);
}

bool QSPLiteVideo::Update()
{
    return m_player && m_player->Update();
}

bool QSPLiteVideo::IsPlaying() const
{
    // Without "autoplay" only the first frame is shown
    return m_player && !m_player->IsFinished() && (m_key.toPlay || !m_player->GetBitmap().IsOk());
}
