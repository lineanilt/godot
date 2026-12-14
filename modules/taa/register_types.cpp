// SPDX-License-Identifier: MPL-2.0
#include "register_types.h"
#include "core/class_db.h"
#include "core/project_settings.h"
#include "taa.h"

static TAA *taa_singleton = nullptr;

void register_taa_types() {
	GLOBAL_DEF("rendering/taa/enabled", false);
	GLOBAL_DEF("rendering/taa/editor_preview", true);
	GLOBAL_DEF("rendering/taa/jitter_pattern", 1);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/taa/jitter_pattern", PropertyInfo(Variant::INT, "rendering/taa/jitter_pattern", PROPERTY_HINT_ENUM, "Halton 8,Halton 16,R2 Sequence"));
	GLOBAL_DEF("rendering/taa/jitter_scale", 1.0f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/taa/jitter_scale", PropertyInfo(Variant::REAL, "rendering/taa/jitter_scale", PROPERTY_HINT_RANGE, "0.0,2.0,0.05"));
	GLOBAL_DEF("rendering/taa/history_blend", 0.9f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/taa/history_blend", PropertyInfo(Variant::REAL, "rendering/taa/history_blend", PROPERTY_HINT_RANGE, "0.0,0.97,0.01"));
	GLOBAL_DEF("rendering/taa/motion_rejection", 0.35f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/taa/motion_rejection", PropertyInfo(Variant::REAL, "rendering/taa/motion_rejection", PROPERTY_HINT_RANGE, "0.0,1.0,0.05"));
	GLOBAL_DEF("rendering/taa/variance_clipping", true);
	GLOBAL_DEF("rendering/taa/variance_gamma", 1.25f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/taa/variance_gamma", PropertyInfo(Variant::REAL, "rendering/taa/variance_gamma", PROPERTY_HINT_RANGE, "0.5,2.5,0.05"));
	GLOBAL_DEF("rendering/taa/catmull_rom_history", true);
	GLOBAL_DEF("rendering/taa/sharpen_intensity", 0.35f);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/taa/sharpen_intensity", PropertyInfo(Variant::REAL, "rendering/taa/sharpen_intensity", PROPERTY_HINT_RANGE, "0.0,1.0,0.05"));
	GLOBAL_DEF("rendering/taa/alpha_scissor_support", true);
	GLOBAL_DEF("rendering/taa/cull_mask", uint32_t(0xFFFFFFFF));
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/taa/cull_mask", PropertyInfo(Variant::INT, "rendering/taa/cull_mask", PROPERTY_HINT_LAYERS_3D_RENDER));
	GLOBAL_DEF("rendering/taa/debug_mode", 0);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/taa/debug_mode", PropertyInfo(Variant::INT, "rendering/taa/debug_mode", PROPERTY_HINT_ENUM, "None,Velocity,Jitter,Clip & Diff"));

	ClassDB::register_virtual_class<TAA>();
	taa_singleton = memnew(TAA);
	taa_singleton->initialize();
}

void unregister_taa_types() {
	if (taa_singleton) {
		memdelete(taa_singleton);
		taa_singleton = nullptr;
	}
}
