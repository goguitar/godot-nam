#include "audio_effect_nam.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <filesystem>
#include <utility>

#include <godot_cpp/classes/audio_server.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "NAM/get_dsp.h"

namespace godot {

static float db_to_linear(float p_db) {
  return std::pow(10.0f, p_db / 20.0f);
}

void AudioEffectNAMInstance::_bind_methods() {}

void AudioEffectNAM::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_model_path", "model_path"), &AudioEffectNAM::set_model_path);
  ClassDB::bind_method(D_METHOD("get_model_path"), &AudioEffectNAM::get_model_path);
  ClassDB::bind_method(D_METHOD("set_input_gain_db", "db"), &AudioEffectNAM::set_input_gain_db);
  ClassDB::bind_method(D_METHOD("get_input_gain_db"), &AudioEffectNAM::get_input_gain_db);
  ClassDB::bind_method(D_METHOD("set_output_gain_db", "db"), &AudioEffectNAM::set_output_gain_db);
  ClassDB::bind_method(D_METHOD("get_output_gain_db"), &AudioEffectNAM::get_output_gain_db);
  ClassDB::bind_method(D_METHOD("clear_model"), &AudioEffectNAM::clear_model);
  ClassDB::bind_method(D_METHOD("get_last_error"), &AudioEffectNAM::get_last_error);

  ADD_PROPERTY(PropertyInfo(Variant::STRING, "model_path", PROPERTY_HINT_FILE, "*.nam"),
               "set_model_path", "get_model_path");
  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "input_gain_db", PROPERTY_HINT_RANGE, "-36,36,0.1,suffix:dB"),
               "set_input_gain_db", "get_input_gain_db");
  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "output_gain_db", PROPERTY_HINT_RANGE, "-36,36,0.1,suffix:dB"),
               "set_output_gain_db", "get_output_gain_db");
}

Ref<AudioEffectInstance> AudioEffectNAM::_instantiate() {
  Ref<AudioEffectNAMInstance> instance;
  instance.instantiate();
  instance->set_base(Ref<AudioEffectNAM>(this));
  return instance;
}

void AudioEffectNAM::set_model_path(const String &p_model_path) {
  std::lock_guard<std::mutex> lock(config_mutex);
  shared_config.model_path = p_model_path.utf8().get_data();
  shared_config.generation += 1;
  emit_changed();
}

String AudioEffectNAM::get_model_path() const {
  std::lock_guard<std::mutex> lock(config_mutex);
  return String(shared_config.model_path.c_str());
}

void AudioEffectNAM::set_input_gain_db(float p_input_gain_db) {
  std::lock_guard<std::mutex> lock(config_mutex);
  shared_config.input_gain_db = p_input_gain_db;
  shared_config.generation += 1;
  emit_changed();
}

float AudioEffectNAM::get_input_gain_db() const {
  std::lock_guard<std::mutex> lock(config_mutex);
  return shared_config.input_gain_db;
}

void AudioEffectNAM::set_output_gain_db(float p_output_gain_db) {
  std::lock_guard<std::mutex> lock(config_mutex);
  shared_config.output_gain_db = p_output_gain_db;
  shared_config.generation += 1;
  emit_changed();
}

float AudioEffectNAM::get_output_gain_db() const {
  std::lock_guard<std::mutex> lock(config_mutex);
  return shared_config.output_gain_db;
}

void AudioEffectNAM::clear_model() {
  set_model_path("");
}

String AudioEffectNAM::get_last_error() const {
  std::lock_guard<std::mutex> lock(config_mutex);
  return last_error;
}

NAMSharedConfig AudioEffectNAM::get_runtime_config() const {
  std::lock_guard<std::mutex> lock(config_mutex);
  return shared_config;
}

void AudioEffectNAM::_set_last_error_threadsafe(const String &p_error) {
  std::lock_guard<std::mutex> lock(config_mutex);
  last_error = p_error;
}

void AudioEffectNAMInstance::_reload_if_needed(int p_frame_count) {
  if (base.is_null()) {
    return;
  }

  const double server_mix_rate = AudioServer::get_singleton()->get_mix_rate();
  if (std::abs(sample_rate - server_mix_rate) > 0.5) {
    sample_rate = server_mix_rate;
    applied_generation = 0;
  }

  const NAMSharedConfig cfg = base->get_runtime_config();
  if (cfg.generation == applied_generation) {
    return;
  }

  input_gain_lin = db_to_linear(cfg.input_gain_db);
  output_gain_lin = db_to_linear(cfg.output_gain_db);

  String error;
  if (_load_models(cfg, p_frame_count, error)) {
    base->_set_last_error_threadsafe("");
  } else {
    left_model.reset();
    right_model.reset();
    base->_set_last_error_threadsafe(error);
  }

  applied_generation = cfg.generation;
}

bool AudioEffectNAMInstance::_load_models(const NAMSharedConfig &p_cfg,
                                          int p_frame_count,
                                          String &r_error) {
  if (p_cfg.model_path.empty()) {
    return false;
  }

  const String model_path = String(p_cfg.model_path.c_str());
  const String global_path = ProjectSettings::get_singleton()->globalize_path(model_path);
  if (!FileAccess::file_exists(global_path)) {
    r_error = vformat("NAM file not found: %s", global_path);
    return false;
  }

  try {
    const std::filesystem::path fs_path(global_path.utf8().get_data());

    std::unique_ptr<nam::DSP> loaded_left = nam::get_dsp(fs_path);
    std::unique_ptr<nam::DSP> loaded_right = nam::get_dsp(fs_path);

    if (!loaded_left || !loaded_right) {
      r_error = "Failed to construct NAM model instance.";
      return false;
    }
    if (loaded_left->NumInputChannels() != 1 || loaded_left->NumOutputChannels() != 1) {
      r_error = vformat("Expected mono NAM model, got %d in / %d out.",
                        loaded_left->NumInputChannels(),
                        loaded_left->NumOutputChannels());
      return false;
    }

    const int max_buffer = std::max(p_frame_count, 64);
    loaded_left->Reset(sample_rate, max_buffer);
    loaded_right->Reset(sample_rate, max_buffer);
    loaded_left->prewarm();
    loaded_right->prewarm();

    left_model = std::move(loaded_left);
    right_model = std::move(loaded_right);
    return true;
  } catch (const std::exception &e) {
    r_error = String("Failed to load NAM model: ") + String(e.what());
    return false;
  }
}

void AudioEffectNAMInstance::_process(const void *src_buffer,
                                      AudioFrame *dst_buffer,
                                      int frame_count) {
  if (frame_count <= 0 || src_buffer == nullptr || dst_buffer == nullptr) {
    return;
  }

  _reload_if_needed(frame_count);

  const AudioFrame *src = static_cast<const AudioFrame *>(src_buffer);

  in_left.resize(frame_count);
  in_right.resize(frame_count);
  out_left.resize(frame_count);
  out_right.resize(frame_count);

  for (int i = 0; i < frame_count; ++i) {
    in_left[i] = static_cast<NAM_SAMPLE>(src[i].left * input_gain_lin);
    in_right[i] = static_cast<NAM_SAMPLE>(src[i].right * input_gain_lin);
    out_left[i] = 0.0;
    out_right[i] = 0.0;
  }

  if (left_model && right_model) {
    in_ptr_left[0] = in_left.data();
    out_ptr_left[0] = out_left.data();
    in_ptr_right[0] = in_right.data();
    out_ptr_right[0] = out_right.data();

    left_model->process(in_ptr_left.data(), out_ptr_left.data(), frame_count);
    right_model->process(in_ptr_right.data(), out_ptr_right.data(), frame_count);

    for (int i = 0; i < frame_count; ++i) {
      dst_buffer[i].left = static_cast<float>(out_left[i]) * output_gain_lin;
      dst_buffer[i].right = static_cast<float>(out_right[i]) * output_gain_lin;
    }
    return;
  }

  const float passthrough_gain = input_gain_lin * output_gain_lin;
  for (int i = 0; i < frame_count; ++i) {
    dst_buffer[i].left = src[i].left * passthrough_gain;
    dst_buffer[i].right = src[i].right * passthrough_gain;
  }
}

} // namespace godot
