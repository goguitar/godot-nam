#include "register_types.h"

#include "audio_effect_nam.h"

#include <godot_cpp/core/class_db.hpp>

void initialize_godot_nam_module(ModuleInitializationLevel p_level) {
  if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
    return;
  }

  ClassDB::register_class<AudioEffectNAM>();
  ClassDB::register_class<AudioEffectNAMInstance>();
}

void uninitialize_godot_nam_module(ModuleInitializationLevel p_level) {
  if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
    return;
  }
}
