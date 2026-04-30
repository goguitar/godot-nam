#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <godot_cpp/classes/audio_effect.hpp>
#include <godot_cpp/classes/audio_effect_instance.hpp>
#include <godot_cpp/classes/audio_frame.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

#include "NAM/dsp.h"

namespace godot {

struct NAMSharedConfig {
  std::string model_path;
  float input_gain_db = 0.0f;
  float output_gain_db = 0.0f;
  uint64_t generation = 1;
};

class AudioEffectNAM;

class AudioEffectNAMInstance : public AudioEffectInstance {
  GDCLASS(AudioEffectNAMInstance, AudioEffectInstance)

  friend class AudioEffectNAM;

private:
  Ref<AudioEffectNAM> base;
  uint64_t applied_generation = 0;
  double sample_rate = 48000.0;
  float input_gain_lin = 1.0f;
  float output_gain_lin = 1.0f;

  std::unique_ptr<nam::DSP> left_model;
  std::unique_ptr<nam::DSP> right_model;

  std::vector<NAM_SAMPLE> in_left;
  std::vector<NAM_SAMPLE> in_right;
  std::vector<NAM_SAMPLE> out_left;
  std::vector<NAM_SAMPLE> out_right;

  std::array<NAM_SAMPLE *, 1> in_ptr_left{};
  std::array<NAM_SAMPLE *, 1> out_ptr_left{};
  std::array<NAM_SAMPLE *, 1> in_ptr_right{};
  std::array<NAM_SAMPLE *, 1> out_ptr_right{};

  void _reload_if_needed(int p_frame_count);
  bool _load_models(const NAMSharedConfig &p_cfg, int p_frame_count, String &r_error);

protected:
  static void _bind_methods();

public:
  void set_base(const Ref<AudioEffectNAM> &p_base) { base = p_base; }
  void _process(const void *src_buffer, AudioFrame *dst_buffer, int frame_count) override;
  bool _process_silence() const override { return true; }
};

class AudioEffectNAM : public AudioEffect {
  GDCLASS(AudioEffectNAM, AudioEffect)

  friend class AudioEffectNAMInstance;

private:
  mutable std::mutex config_mutex;
  NAMSharedConfig shared_config;
  String last_error;

  void _set_last_error_threadsafe(const String &p_error);

protected:
  static void _bind_methods();

public:
  AudioEffectNAM() = default;
  ~AudioEffectNAM() override = default;

  Ref<AudioEffectInstance> _instantiate() override;

  void set_model_path(const String &p_model_path);
  String get_model_path() const;

  void set_input_gain_db(float p_input_gain_db);
  float get_input_gain_db() const;

  void set_output_gain_db(float p_output_gain_db);
  float get_output_gain_db() const;

  void clear_model();
  String get_last_error() const;

  NAMSharedConfig get_runtime_config() const;
};

} // namespace godot
