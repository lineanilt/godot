/**************************************************************************/
/*  check_box.cpp                                                         */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "check_box.h"

#include "servers/visual_server.h"

Size2 CheckBox::get_icon_size() const {
	Ref<Texture> checked = Control::get_icon("checked");
	Ref<Texture> checked_disabled = Control::get_icon("checked_disabled");
	Ref<Texture> unchecked = Control::get_icon("unchecked");
	Ref<Texture> unchecked_disabled = Control::get_icon("unchecked_disabled");
	Ref<Texture> radio_checked = Control::get_icon("radio_checked");
	Ref<Texture> radio_unchecked = Control::get_icon("radio_unchecked");
	Ref<Texture> radio_checked_disabled = Control::get_icon("radio_checked_disabled");
	Ref<Texture> radio_unchecked_disabled = Control::get_icon("radio_unchecked_disabled");

	Size2 tex_size = Size2(0, 0);
	if (!checked.is_null()) {
		tex_size = Size2(checked->get_width(), checked->get_height());
	}
	if (!unchecked.is_null()) {
		tex_size = Size2(MAX(tex_size.width, unchecked->get_width()), MAX(tex_size.height, unchecked->get_height()));
	}
	if (!radio_checked.is_null()) {
		tex_size = Size2(MAX(tex_size.width, radio_checked->get_width()), MAX(tex_size.height, radio_checked->get_height()));
	}
	if (!radio_unchecked.is_null()) {
		tex_size = Size2(MAX(tex_size.width, radio_unchecked->get_width()), MAX(tex_size.height, radio_unchecked->get_height()));
	}
	if (!checked_disabled.is_null()) {
		tex_size = Size2(MAX(tex_size.width, checked_disabled->get_width()), MAX(tex_size.height, checked_disabled->get_height()));
	}
	if (!unchecked_disabled.is_null()) {
		tex_size = Size2(MAX(tex_size.width, unchecked_disabled->get_width()), MAX(tex_size.height, unchecked_disabled->get_height()));
	}
	if (!radio_checked_disabled.is_null()) {
		tex_size = Size2(MAX(tex_size.width, radio_checked_disabled->get_width()), MAX(tex_size.height, radio_checked_disabled->get_height()));
	}
	if (!radio_unchecked_disabled.is_null()) {
		tex_size = Size2(MAX(tex_size.width, radio_unchecked_disabled->get_width()), MAX(tex_size.height, radio_unchecked_disabled->get_height()));
	}
	return tex_size;
}

Size2 CheckBox::_get_expanded_icon_size() const {
	Size2 tex_size = get_icon_size();
	if (tex_size.width <= 0 || tex_size.height <= 0) {
		return Size2(0, 0);
	}

	Ref<StyleBox> sb = get_stylebox("normal");
	Size2 available_size = get_size();
	available_size.x -= sb->get_margin(MARGIN_LEFT) + sb->get_margin(MARGIN_RIGHT);
	available_size.y -= sb->get_margin(MARGIN_TOP) + sb->get_margin(MARGIN_BOTTOM);
	available_size.x = MAX(0.0f, available_size.x);
	available_size.y = MAX(0.0f, available_size.y);

	float icon_width = tex_size.width * available_size.height / tex_size.height;
	float icon_height = available_size.height;
	if (icon_width > available_size.width) {
		icon_width = available_size.width;
		icon_height = tex_size.height * icon_width / tex_size.width;
	}

	return Size2(icon_width, icon_height);
}

void CheckBox::_update_internal_margin() {
	if (expand_checkbox_icon) {
		_set_internal_margin(MARGIN_LEFT, _get_expanded_icon_size().width);
	} else {
		_set_internal_margin(MARGIN_LEFT, get_icon_size().width);
	}
}

Size2 CheckBox::get_minimum_size() const {
	Size2 minsize = Button::get_minimum_size();
	Size2 tex_size = get_icon_size();
	Ref<StyleBox> sb = get_stylebox("normal");

	if (expand_checkbox_icon) {
		if (tex_size.height > 0) {
			float available_height = MAX(0.0f, minsize.height - sb->get_margin(MARGIN_TOP) - sb->get_margin(MARGIN_BOTTOM));
			tex_size.width = tex_size.width * available_height / tex_size.height;
			tex_size.height = available_height;
		}
	} else {
		minsize.height = MAX(minsize.height, tex_size.height + sb->get_margin(MARGIN_TOP) + sb->get_margin(MARGIN_BOTTOM));
	}

	minsize.width += tex_size.width;
	if (get_text().length() > 0) {
		minsize.width += get_constant("hseparation");
	}

	return minsize;
}

void CheckBox::_notification(int p_what) {
	if (p_what == NOTIFICATION_THEME_CHANGED || (p_what == NOTIFICATION_RESIZED && expand_checkbox_icon)) {
		_update_internal_margin();
	} else if (p_what == NOTIFICATION_DRAW) {
		RID ci = get_canvas_item();

		Ref<Texture> on = Control::get_icon(vformat("%s%s", is_radio() ? "radio_checked" : "checked", is_disabled() ? "_disabled" : ""));
		Ref<Texture> off = Control::get_icon(vformat("%s%s", is_radio() ? "radio_unchecked" : "unchecked", is_disabled() ? "_disabled" : ""));
		Ref<StyleBox> sb = get_stylebox("normal");

		Ref<Texture> tex = is_pressed() ? on : off;
		if (!tex.is_null()) {
			Vector2 ofs;
			ofs.x = sb->get_margin(MARGIN_LEFT);

			if (expand_checkbox_icon) {
				Size2 icon_size = _get_expanded_icon_size();
				Size2 draw_size = icon_size;
				if (tex->get_width() > 0 && tex->get_height() > 0) {
					float tex_width = tex->get_width() * icon_size.height / tex->get_height();
					float tex_height = icon_size.height;
					if (tex_width > icon_size.width) {
						tex_width = icon_size.width;
						tex_height = tex->get_height() * tex_width / tex->get_width();
					}
					draw_size = Size2(tex_width, tex_height);
				}
				ofs.x += (icon_size.width - draw_size.width) / 2;
				ofs.y = int((get_size().height - draw_size.height) / 2) + get_constant("check_vadjust");

				if (draw_size.width > 0 && draw_size.height > 0) {
					tex->draw_rect(ci, Rect2(ofs, draw_size));
				}
			} else {
				ofs.y = int((get_size().height - get_icon_size().height) / 2) + get_constant("check_vadjust");
				tex->draw(ci, ofs);
			}
		}
	}
}

void CheckBox::set_expand_checkbox_icon(bool p_expand) {
	if (expand_checkbox_icon != p_expand) {
		expand_checkbox_icon = p_expand;
		_update_internal_margin();
		update();
		minimum_size_changed();
	}
}

bool CheckBox::is_expand_checkbox_icon() const {
	return expand_checkbox_icon;
}

void CheckBox::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_expand_checkbox_icon", "enabled"), &CheckBox::set_expand_checkbox_icon);
	ClassDB::bind_method(D_METHOD("is_expand_checkbox_icon"), &CheckBox::is_expand_checkbox_icon);

	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "expand_checkbox_icon"), "set_expand_checkbox_icon", "is_expand_checkbox_icon");
}

bool CheckBox::is_radio() {
	return get_button_group().is_valid();
}

CheckBox::CheckBox(const String &p_text) :
		Button(p_text) {
	set_toggle_mode(true);
	set_text_align(ALIGN_LEFT);
	_update_internal_margin();
}

CheckBox::~CheckBox() {
}
