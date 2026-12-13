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
#ifndef H_OGUI_FRAME
#define H_OGUI_FRAME

#include <cmath>
#include <ogui/ogui.h>

namespace OGUI {

/** A widget that has a border of _width_ thickness.
    Usually used to visually group other widgets together
*/
class FrameWidget : public StaticWidget
{
  unsigned m_Color;
  int      m_Width;
  int      m_CornerRadius;
protected:
  FrameWidget() 
  : m_Color(get_skin_color(SKIN_COLOR_FRAME))
  , m_Width(3) 
  , m_CornerRadius(0)
  {}
public:
  OGUI_DECLARE_WIDGET(FrameWidget);

  /** Set the color of the frame border */
  virtual void set_color(const unsigned& color) { INVALIDATING_ASSIGN(m_Color,color); }
  virtual void set_width(const unsigned& width) { INVALIDATING_ASSIGN(m_Width,int(width)); }

  /** Set the radius of the outer corners.  The default is 0, for square corners */
  virtual void set_corner_radius(const unsigned& radius) { INVALIDATING_ASSIGN(m_CornerRadius,int(radius)); }

  /** Rounded corners need blending, so that the parent shows around them */
  virtual bool blended_draw() const override { return m_CornerRadius>0; }

  virtual Rect get_children_clip_region() const override
  {
    Rect r=StaticWidget::get_children_clip_region();
    return r.inflate(-int(m_Width));
  }

  virtual void redraw() override
  {
    Image& target=get_redraw_target();
    target.fill(0);
    fRect rect(target.get_rect());
    unsigned color=set_alpha(m_Color,255);
    draw_rounded_rect(target,rect,float(m_CornerRadius),brighten(color,0.15f),color);
    rect.inflate(-float(m_Width));
    draw_rounded_rect(target,rect,float(Max(m_CornerRadius-m_Width,0)),get_skin_color(SKIN_COLOR_DEFAULT_FILL));
  }

  virtual Point get_minimum_size() const override
  {
    return Point(m_Width*2,m_Width*2)+StaticWidget::get_minimum_size();
  }
};

typedef std::shared_ptr<FrameWidget> frame_widget_ptr;

} // namespace OGUI

#endif // H_OGUI_FRAME

