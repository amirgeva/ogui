/***************************************************************************
Copyright (c) 2013-2014, Amir Geva
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

* Redistributions of source code must retain the above copyright notice, this
list of conditions and the following disclaimer.

* Redistributions in binary form must reproduce the above copyright notice,
this list of conditions and the following disclaimer in the documentation
and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
***************************************************************************/
#include "stdafx.h"

namespace OGUI {

  static const float BUTTON_RADIUS = 4.0f;
  static const int   MARK_MINIMUM_SIZE = 20;

  void ButtonWidget::redraw()
  {
    Image& target = get_redraw_target();
    target.fill(0);
    unsigned fill = get_skin_color(SKIN_COLOR_DEFAULT_FILL);
    unsigned hilight = get_skin_color(SKIN_COLOR_BUTTON_HILIGHT);
    unsigned lolight = get_skin_color(SKIN_COLOR_BUTTON_LOLIGHT);
    fRect rect(target.get_rect());
    draw_rounded_rect(target, rect, BUTTON_RADIUS, set_alpha(lolight, m_Hovered || m_Pressed ? 190 : 130));
    rect.inflate(-1);
    if (m_Pressed)
    {
      // Darker at the top, as if shaded by the border
      draw_rounded_rect(target, rect, BUTTON_RADIUS - 1, mix_colors(fill, lolight, 0.28f), mix_colors(fill, lolight, 0.14f));
    }
    else
    {
      // Thin light edge below the top border
      draw_rounded_rect(target, rect, BUTTON_RADIUS - 1, mix_colors(fill, hilight, 0.9f));
      rect.top += 1;
      draw_rounded_rect(target, rect, BUTTON_RADIUS - 1,
        mix_colors(fill, hilight, m_Hovered ? 0.85f : 0.55f),
        mix_colors(fill, hilight, m_Hovered ? 0.35f : 0.0f));
    }
  }

  /** Draws the empty box or circle of a checkbox or radio button, in the middle of the widget
      Returns the rectangle it occupies
  */
  static fRect draw_mark_background(Image& target, ButtonWidget* button, bool round)
  {
    target.fill(0);
    unsigned fill = button->get_skin_color(SKIN_COLOR_DEFAULT_FILL);
    unsigned hilight = button->get_skin_color(SKIN_COLOR_BUTTON_HILIGHT);
    unsigned lolight = button->get_skin_color(SKIN_COLOR_BUTTON_LOLIGHT);
    int w = target.get_width(), h = target.get_height();
    int size = int(Min(w, h)*0.7f + 0.5f);
    Point pos((w - size) / 2, (h - size) / 2);
    fRect rect(Rect(pos, pos + Point(size, size)));
    float radius = round ? size*0.5f : size*0.2f;
    unsigned border = set_alpha(lolight, 150);
    if (button->get_hovered()) border = button->get_skin_color(SKIN_COLOR_CHECK_COLOR);
    draw_rounded_rect(target, rect, radius, border);
    fRect inner = rect;
    inner.inflate(-1);
    // get_pressed() stays true while checked, so the box itself looks the same in both states
    draw_rounded_rect(target, inner, radius - 1, mix_colors(fill, hilight, 0.7f), mix_colors(fill, hilight, 0.95f));
    return rect;
  }

  static Point get_mark_minimum_size(const Point& size)
  {
    return Point(Max(size.x, MARK_MINIMUM_SIZE), Max(size.y, MARK_MINIMUM_SIZE));
  }

  Point CheckboxWidget::get_minimum_size() const
  {
    return get_mark_minimum_size(ToggleButtonWidget::get_minimum_size());
  }

  void CheckboxWidget::redraw()
  {
    Image& target = get_redraw_target();
    fRect rect = draw_mark_background(target, this, false);
    if (get_button_down())
    {
      unsigned color = get_skin_color(SKIN_COLOR_CHECK_COLOR);
      float size = rect.get_width();
      fPoint tl = rect.top_left();
      fPoint left = tl + fPoint(0.24f, 0.52f)*size;
      fPoint bottom = tl + fPoint(0.43f, 0.72f)*size;
      fPoint right = tl + fPoint(0.77f, 0.29f)*size;
      draw_smooth_line(target, left, bottom, size*0.14f, color);
      draw_smooth_line(target, bottom, right, size*0.14f, color);
    }
  }

  Point RadioButtonWidget::get_minimum_size() const
  {
    return get_mark_minimum_size(ToggleButtonWidget::get_minimum_size());
  }

  void RadioButtonWidget::redraw()
  {
    Image& target = get_redraw_target();
    fRect rect = draw_mark_background(target, this, true);
    if (get_button_down())
    {
      float size = rect.get_width();
      rect.inflate(-size*0.26f);
      draw_rounded_rect(target, rect, size, get_skin_color(SKIN_COLOR_CHECK_COLOR));
    }
  }


  void RadioGroupWidget::add_child(widget_ptr w)
  {
    StaticWidget::add_child(w);
    collect_descendants(w, "RadioButtonWidget", m_Buttons);
    for (auto& button : m_Buttons)
    {
      button->add_listener(get_name(), "toggled", [this, button](const xstring& name, const xstring& event_type, const xstring& param)
      {
        if (param == "down")
        {
          for (auto& cand : m_Buttons)
          {
            if (cand != button)
            {
              radio_button_widget_ptr other = RadioButtonWidget::cast(cand);
              other->set_button_down(false);
            }
          }
          selection_changed(button->get_name());
        }
      });
    }
  }

} // namespace OGUI
