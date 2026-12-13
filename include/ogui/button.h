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
#ifndef H_OGUI_BUTTON
#define H_OGUI_BUTTON

namespace OGUI {

/** Generic button behavior, with no content
    Used as a base class, not usually instantiated
*/
class ButtonWidget : public StaticWidget
{
  bool       m_Pressed;
  bool       m_Hovered;
protected:
  ButtonWidget() 
  : m_Pressed(false) 
  , m_Hovered(false)
  {}
public:
  OGUI_DECLARE_WIDGET(ButtonWidget);

  virtual Point get_children_offset() const override 
  { 
    int p=m_Pressed?1:0;
    return Point(p,p);
  }

  virtual Point get_minimum_size() const { return Point(2,2)+StaticWidget::get_minimum_size(); }

  virtual Rect get_children_clip_region() const override
  {
    Rect r=StaticWidget::get_children_clip_region();
    return r.inflate(-1);
  }

  /** Blended, so that the parent shows around the rounded corners */
  virtual bool blended_draw() const override { return true; }

  virtual void redraw() override;

  /** The content of a button does not respond to the mouse, only the button itself */
  virtual widget_ptr find_leaf_widget(const Point& pos) override { return widget_ptr(); }

  virtual bool on_mouse_enter(const Point& pos) override
  {
    INVALIDATING_ASSIGN(m_Hovered,true);
    return StaticWidget::on_mouse_enter(pos);
  }

  virtual bool on_mouse_leave(const Point& pos) override
  {
    INVALIDATING_ASSIGN(m_Hovered,false);
    return StaticWidget::on_mouse_leave(pos);
  }

  /** Returns true while the mouse cursor is over the button */
  virtual bool get_hovered() const { return m_Hovered; }

  /** Set the pressed state of the button.  For a non-toggle button this is temporary
      until a mouse_up event occurs. */
  virtual void set_pressed(const bool& pressed) { INVALIDATING_ASSIGN(m_Pressed,pressed); }
  
  /** Returns the pressed state of the button */
  virtual bool get_pressed() const       { return m_Pressed; }
};

typedef std::shared_ptr<ButtonWidget> button_widget_ptr;

/** Standard click button, with no content.  Can be instantiated
    when the content is not simple text.  Use add_child to add content
*/
class PushButtonWidget : public ButtonWidget
{
public:
  OGUI_DECLARE_WIDGET(PushButtonWidget);

  virtual bool on_mouse_down(int button, const Point& pos) override
  {
    set_pressed(true);
    ButtonWidget::on_mouse_down(button,pos);
    OGUIManager::instance()->capture_mouse(this);
    return true;
  }

  virtual bool on_mouse_up(int button, const Point& pos) override
  {
    set_pressed(false);
    if (get_rect().point_inside(pos + get_rect().top_left()))
      raise_event("clicked");
    return true;
  }
};

typedef std::shared_ptr<PushButtonWidget> push_button_widget_ptr;

/** Standard button with text on it */
class TextPushButtonWidget : public PushButtonWidget
{
  text_widget_ptr m_TextWidget;
protected:
  TextPushButtonWidget(const xstring& text="")
  {
    m_TextWidget=TextWidget::create(text);
    add_child(m_TextWidget);
  }
public:
  OGUI_DECLARE_WIDGET(TextPushButtonWidget);

  virtual Point get_minimum_size() const override { return Point(14,6)+PushButtonWidget::get_minimum_size(); }

  virtual void set_color(unsigned color) { m_TextWidget->set_color(color); }
  virtual void set_text(const xstring& text) { m_TextWidget->set_text(text); }
};

typedef std::shared_ptr<TextPushButtonWidget> text_push_button_widget_ptr;

/** Toggle button base class, clicking the button toggles its state between pressed and not. */
class ToggleButtonWidget : public ButtonWidget
{
protected:
  bool m_ButtonDown;
  ToggleButtonWidget() : m_ButtonDown(false) {}

  virtual bool button_clicked_state(bool old_state) const
  {
    return !old_state;
  }
public:
  OGUI_DECLARE_WIDGET(ToggleButtonWidget);

  /** Returns current state of the toggle */
  bool get_button_down() const { return m_ButtonDown; }

  /** Modify the toggle state.  raises an event if changed */
  void set_button_down(bool state) 
  { 
    if (state != m_ButtonDown)
    {
      invalidate();
      m_ButtonDown = state;
      set_pressed(m_ButtonDown);
      raise_event("toggled", (m_ButtonDown ? "down" : "up"));
    }
  }

  virtual bool on_mouse_down(int button, const Point& pos) override
  {
    set_pressed(true);
    ButtonWidget::on_mouse_down(button, pos);
    OGUIManager::instance()->capture_mouse(this);
    return true;
  }

  virtual bool on_mouse_up(int button, const Point& pos) override
  {
    if (get_rect().point_inside(pos+get_rect().top_left()))
    {
      bool new_state=button_clicked_state(m_ButtonDown);
      set_button_down(new_state);
    }
    set_pressed(m_ButtonDown);
    return true;
  }
};

typedef std::shared_ptr<ToggleButtonWidget> toggle_button_widget_ptr;

/** A toggle button with a checkbox appearance, a box with a check mark */
class CheckboxWidget : public ToggleButtonWidget
{
protected:
  CheckboxWidget()
  {
    set_layout_preference(Point(LAYOUT_TIGHT, LAYOUT_TIGHT));
  }
public:
  OGUI_DECLARE_WIDGET(CheckboxWidget);

  virtual Point get_minimum_size() const override;
  virtual void redraw() override;
};

typedef std::shared_ptr<CheckboxWidget> checkbox_widget_ptr;

/** Radio button, a toggle button variant with a round appearance
    filled when selected.
    When this widget is a child of a RadioGroupWidget, only
    one RadioButtonWidget can be selected at any time
*/
class RadioButtonWidget : public ToggleButtonWidget
{
protected:
  virtual bool button_clicked_state(bool old_state) const override { return true; }
  RadioButtonWidget()
  {
    set_property("RadioButton", "YES");
  }
public:
  OGUI_DECLARE_WIDGET(RadioButtonWidget);

  virtual Point get_minimum_size() const override;
  virtual void redraw() override;
};

typedef std::shared_ptr<RadioButtonWidget> radio_button_widget_ptr;

/** Grouping Widget that makes sure that child radio buttons behave as
    expected and only one can be selected */
class RadioGroupWidget : public StaticWidget
{
  widgets_vec m_Buttons;
  void selection_changed(const xstring& name)
  {
    raise_event("select", name);
  }
public:
  OGUI_DECLARE_WIDGET(RadioGroupWidget);

  virtual void add_child(widget_ptr w) override;

};

typedef std::shared_ptr<RadioGroupWidget> radio_group_widget_ptr;

} // namespace OGUI

#endif // H_OGUI_BUTTON

