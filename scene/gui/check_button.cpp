/**************************************************************************/
/*  check_button.cpp                                                      */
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

#include "check_button.h"

#include "core/print_string.h"
#include "servers/visual_server.h"

Size2 CheckButton::get_icon_size() const {
	Ref<Texture> on = Control::get_icon(is_disabled() ? "on_disabled" : "on");
	Ref<Texture> off = Control::get_icon(is_disabled() ? "off_disabled" : "off");
	Size2 tex_size = Size2(0, 0);
	if (!on.is_null()) {
		tex_size = Size2(on->get_width(), on->get_height());
	}
	if (!off.is_null()) {
		tex_size = Size2(MAX(tex_size.width, off->get_width()), MAX(tex_size.height, off->get_height()));
	}

	return tex_size;
}

Size2 CheckButton::_get_expanded_icon_size() const {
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

void CheckButton::_update_internal_margin() {
	if (expand_checkbox_icon) {
		_set_internal_margin(MARGIN_RIGHT, _get_expanded_icon_size().width);
	} else {
		_set_internal_margin(MARGIN_RIGHT, get_icon_size().width);
	}
}

Size2 CheckButton::get_minimum_size() const {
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

void CheckButton::_notification(int p_what) {
	if (p_what == NOTIFICATION_THEME_CHANGED || (p_what == NOTIFICATION_RESIZED && expand_checkbox_icon)) {
		_update_internal_margin();
	} else if (p_what == NOTIFICATION_DRAW) {
		RID ci = get_canvas_item();

		Ref<Texture> on = Control::get_icon(is_disabled() ? "on_disabled" : "on");
		Ref<Texture> off = Control::get_icon(is_disabled() ? "off_disabled" : "off");

		Ref<StyleBox> sb = get_stylebox("normal");
		Ref<Texture> tex = is_pressed() ? on : off;

		if (!tex.is_null()) {
			Vector2 ofs;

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
				ofs.x = get_size().width - (icon_size.width + sb->get_margin(MARGIN_RIGHT)) + (icon_size.width - draw_size.width) / 2;
				ofs.y = (get_size().height - draw_size.height) / 2 + get_constant("check_vadjust");

				if (draw_size.width > 0 && draw_size.height > 0) {
					tex->draw_rect(ci, Rect2(ofs, draw_size));
				}
			} else {
				Size2 tex_size = get_icon_size();

				ofs.x = get_size().width - (tex_size.width + sb->get_margin(MARGIN_RIGHT));
				ofs.y = (get_size().height - tex_size.height) / 2 + get_constant("check_vadjust");

				tex->draw(ci, ofs);
			}
		}
	}
}

void CheckButton::set_expand_checkbox_icon(bool p_expand) {
	if (expand_checkbox_icon != p_expand) {
		expand_checkbox_icon = p_expand;
		_update_internal_margin();
		update();
		minimum_size_changed();
	}
}

bool CheckButton::is_expand_checkbox_icon() const {
	return expand_checkbox_icon;
}

void CheckButton::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_expand_checkbox_icon", "enabled"), &CheckButton::set_expand_checkbox_icon);
	ClassDB::bind_method(D_METHOD("is_expand_checkbox_icon"), &CheckButton::is_expand_checkbox_icon);

	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "expand_checkbox_icon"), "set_expand_checkbox_icon", "is_expand_checkbox_icon");
}

CheckButton::CheckButton() {
	set_toggle_mode(true);
	set_text_align(ALIGN_LEFT);

	_update_internal_margin();
}

CheckButton::~CheckButton() {
}
