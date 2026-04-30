#include "register_types.h"

#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

extern "C" {

GDExtensionBool GDE_EXPORT gdext_nam_init(const GDExtensionInterface *p_interface,
                                          GDExtensionClassLibraryPtr p_library,
                                          GDExtensionInitialization *r_initialization) {
  GDExtensionBinding::InitObject init_obj(p_interface, p_library, r_initialization);
  init_obj.register_initializer(initialize_godot_nam_module);
  init_obj.register_terminator(uninitialize_godot_nam_module);
  init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
  return init_obj.init();
}
}
