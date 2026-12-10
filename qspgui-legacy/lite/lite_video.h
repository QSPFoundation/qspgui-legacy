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

#pragma once

#include <litehtml.h>
#include <litehtml/el_image.h>
#include "../video/video_pool.h"

class QSPLiteContainer;

// A replaced element like <img>, the picture comes from the player
class QSPLiteVideo : public litehtml::el_image
{
public:
    QSPLiteVideo(const std::shared_ptr<litehtml::document> &doc, QSPLiteContainer &container, QSPVideo::PlayerKey key,
                 std::unique_ptr<VideoPlayer> player);
    ~QSPLiteVideo() override;

    // Like a browser that supports <video>, never show the fallback content inside the tag
    bool appendChild([[maybe_unused]] const litehtml::element::ptr &el) override { return false; }
    void compute_styles(bool recursive = true) override;
    void get_content_size(litehtml::size &sz, litehtml::pixel_t max_width) override;
    void draw(litehtml::uint_ptr hdc, litehtml::pixel_t x, litehtml::pixel_t y, const litehtml::position *clip,
              const std::shared_ptr<litehtml::render_item> &ri) override;

    // Returns true if the picture changed
    bool Update();
    [[nodiscard]] bool IsPlaying() const;

private:
    QSPLiteContainer &m_container;
    QSPVideo::PlayerKey m_key;
    std::unique_ptr<VideoPlayer> m_player;
    wxSize m_targetSize;
};
