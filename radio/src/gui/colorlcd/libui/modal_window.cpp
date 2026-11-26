/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   libopenui - https://github.com/opentx/libopenui
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "modal_window.h"

#include "etx_lv_theme.h"
#include "mainwindow.h"

// Modal overlay style (for dimming background)
void modal_window_constructor(const lv_obj_class_t* class_p, lv_obj_t* obj)
{
  etx_obj_add_style(obj, styles->bg_opacity_50, LV_PART_MAIN);
  etx_bg_color(obj, COLOR_BLACK_INDEX, LV_PART_MAIN);
}

static const lv_obj_class_t modal_window_class = {
    .base_class = &window_base_class,
    .constructor_cb = modal_window_constructor,
    .destructor_cb = nullptr,
    .user_data = nullptr,
    .event_cb = nullptr,
    .width_def = 0,
    .height_def = 0,
    .editable = LV_OBJ_CLASS_EDITABLE_INHERIT,
    .group_def = LV_OBJ_CLASS_EDITABLE_INHERIT,
    .instance_size = sizeof(lv_obj_t)};

static lv_obj_t* modal_create(lv_obj_t* parent)
{
  return etx_create(&modal_window_class, parent);
}

ModalWindow::ModalWindow(bool closeWhenClickOutside) :
    Window(MainWindow::instance(), {0, 0, LCD_W, LCD_H}, modal_create),
    closeWhenClickOutside(closeWhenClickOutside)
{
  setWindowFlag(OPAQUE);
  pushLayer();
}

void ModalWindow::onClicked()
{
  if (closeWhenClickOutside) {
    // Call onCancel of first child (if one exists)
    if (children.size() > 0)
      children.front()->onCancel();
    else
      closeWindow();
  }
}

static void modalTranslateYCb(void* obj, int32_t v)
{
  lv_obj_set_style_translate_y((lv_obj_t*)obj, (lv_coord_t)v, LV_PART_MAIN);
}

static void modalBackdropOpaCb(void* obj, int32_t v)
{
  lv_obj_set_style_bg_opa((lv_obj_t*)obj, (lv_opa_t)v, LV_PART_MAIN);
}

void animateModalPopupOpen(lv_obj_t* backdrop, lv_obj_t* content)
{
  if (!backdrop || !content) return;
  lv_obj_set_style_bg_opa(backdrop, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_translate_y(content, 40, LV_PART_MAIN);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, backdrop);
  lv_anim_set_exec_cb(&a, modalBackdropOpaCb);
  lv_anim_set_values(&a, LV_OPA_TRANSP, LV_OPA_50);
  lv_anim_set_time(&a, 180);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);

  lv_anim_t b;
  lv_anim_init(&b);
  lv_anim_set_var(&b, content);
  lv_anim_set_exec_cb(&b, modalTranslateYCb);
  lv_anim_set_values(&b, 40, 0);
  lv_anim_set_time(&b, 220);
  lv_anim_set_path_cb(&b, lv_anim_path_overshoot);
  lv_anim_start(&b);
}

static void objSetY(void* o, int32_t v)
{
  lv_obj_set_y((lv_obj_t*)o, (lv_coord_t)v);
}

static void setPageZoomOpenProgress(void* o, int32_t p)
{
  auto obj = (lv_obj_t*)o;
  lv_coord_t w = 280 + ((LCD_W - 280) * p) / 256;
  lv_coord_t h = 160 + ((LCD_H - 160) * p) / 256;
  lv_obj_set_pos(obj, (LCD_W - w) / 2, (LCD_H - h) / 2);
  lv_obj_set_size(obj, w, h);
}

static void setPageZoomCloseProgress(void* o, int32_t p)
{
  auto obj = (lv_obj_t*)o;
  lv_coord_t w = 240 + ((LCD_W - 240) * p) / 256;
  lv_coord_t h = 136 + ((LCD_H - 136) * p) / 256;
  lv_obj_set_pos(obj, (LCD_W - w) / 2, (LCD_H - h) / 2);
  lv_obj_set_size(obj, w, h);
}

void animatePageZoomOpen(lv_obj_t* obj)
{
  if (!obj) return;
  lv_obj_clear_flag(obj, LV_OBJ_FLAG_USER_1);
  lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, obj);
  lv_anim_set_exec_cb(&a, setPageZoomOpenProgress);
  lv_anim_set_values(&a, 0, 256);
  lv_anim_set_delay(&a, 1);
  lv_anim_set_time(&a, 200);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_set_ready_cb(&a, [](lv_anim_t* anim) {
    auto target = (lv_obj_t*)anim->var;
    if (target) {
      lv_obj_set_pos(target, 0, 0);
      lv_obj_set_size(target, LCD_W, LCD_H);
      lv_obj_invalidate(target);
    }
  });
  lv_anim_start(&a);
}

void animatePageZoomClose(lv_obj_t* obj, Window* win)
{
  if (!obj || !win) return;
  if (lv_obj_has_flag(obj, LV_OBJ_FLAG_USER_1)) return;
  lv_obj_add_flag(obj, LV_OBJ_FLAG_USER_1);
  lv_anim_del(obj, setPageZoomOpenProgress);
  lv_anim_del(obj, setPageZoomCloseProgress);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, obj);
  lv_anim_set_exec_cb(&a, setPageZoomCloseProgress);
  lv_anim_set_values(&a, 256, 0);
  lv_anim_set_time(&a, 150);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
  lv_anim_set_user_data(&a, win);
  lv_anim_set_ready_cb(&a, [](lv_anim_t* anim) {
    if (anim->user_data) {
      ((Window*)anim->user_data)->closeWindow();
    }
  });
  lv_anim_start(&a);
}

static lv_obj_t* s_toastObj = nullptr;

static void toastSetY(void* o, int32_t v)
{
  objSetY(o, v);
}

void showDynamicToast(const char* text)
{
  if (!text) return;
  if (s_toastObj) {
    lv_anim_del(s_toastObj, nullptr);
    lv_obj_del(s_toastObj);
    s_toastObj = nullptr;
  }

  lv_obj_t* pill = lv_obj_create(lv_layer_top());
  s_toastObj = pill;
  lv_obj_clear_flag(pill, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(pill, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_color(pill, lv_color_hex(0x18181C), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(pill, LV_OPA_90, LV_PART_MAIN);
  lv_obj_set_style_radius(pill, LV_RADIUS_CIRCLE, LV_PART_MAIN);
  lv_obj_set_style_pad_hor(pill, 16, LV_PART_MAIN);
  lv_obj_set_style_pad_ver(pill, 6, LV_PART_MAIN);
  lv_obj_set_style_border_width(pill, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(pill, lv_color_hex(0x3A3A44), LV_PART_MAIN);

  lv_obj_t* lbl = lv_label_create(pill);
  lv_label_set_text(lbl, text);
  lv_obj_set_style_text_color(lbl, lv_color_white(), LV_PART_MAIN);

  lv_obj_align(pill, LV_ALIGN_TOP_MID, 0, -36);

  lv_obj_add_event_cb(pill, [](lv_event_t* e) {
    if (lv_event_get_target(e) == s_toastObj) {
      s_toastObj = nullptr;
    }
  }, LV_EVENT_DELETE, nullptr);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, pill);
  lv_anim_set_exec_cb(&a, toastSetY);
  lv_anim_set_values(&a, -36, 10);
  lv_anim_set_time(&a, 220);
  lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
  lv_anim_start(&a);

  lv_anim_t out;
  lv_anim_init(&out);
  lv_anim_set_var(&out, pill);
  lv_anim_set_exec_cb(&out, toastSetY);
  lv_anim_set_values(&out, 10, -36);
  lv_anim_set_time(&out, 180);
  lv_anim_set_delay(&out, 1100);
  lv_anim_set_path_cb(&out, lv_anim_path_ease_in);
  lv_anim_set_ready_cb(&out, [](lv_anim_t* anim) {
    lv_obj_del((lv_obj_t*)anim->var);
  });
  lv_anim_start(&out);
}
