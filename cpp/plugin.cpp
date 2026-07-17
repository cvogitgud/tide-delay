#include "clap/helpers/plugin.hh"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "clap/helpers/plugin.hxx"

using Plugin =
    clap::helpers::Plugin<clap::helpers::MisbehaviourHandler::Terminate,
                          clap::helpers::CheckingLevel::Maximal>;

enum Waveshape {
  SINE,
  SAWTOOTH,
  TRIANGLE,
};

// Low-pass Filter frequency: mapped logarithmically from [0, 1] to [100, 10000]
// Hz
static constexpr float LP_FREQ_MIN = 100.0f;
static constexpr float LP_FREQ_MAX = 20'000.0f;

static constexpr int NUM_STAGES = 10;

// Rate (LFO Frequency): mapped logarithmically from [0, 1] to [0, 20] Hz
static constexpr float RATE_MIN = 0.0f;
static constexpr float RATE_MAX = 20.0f;

static float map_frequency_param(float param01, float min, float max) {
  return min * std::pow(max / min, param01);
}

static float db_to_gain(float db) { return std::pow(10.0f, db / 20.0f); }

class LFO {
 private:
  float frequency{};
  float sampleRate{};
  float phase{};
  float phaseIncrement{};

 public:
  LFO(float sampleRate) : sampleRate(sampleRate), frequency(1.0), phase(0.0) {
    updatePhaseIncrement();
  }

  void setFrequency(float freq) {
    frequency = freq;
    updatePhaseIncrement();
  }

  void setSampleRate(float sr) {
    sampleRate = sr;
    updatePhaseIncrement();
  }

  void updatePhaseIncrement() { phaseIncrement = frequency / sampleRate; }

  float getValue(int mode) {
    float value = 0;
    switch (mode) {
      case SINE:
        value = std::sin(phase * 2.0 * M_PI);
        break;
      case SAWTOOTH:
        value = 2 * phase - 1;
        break;
      case TRIANGLE:
        if (phase < 0.5) {
          value = (phase * 4.0) - 1.0;
        } else {
          value = 3.0 - (phase * 4.0);
        }
    }

    phase += phaseIncrement;
    if (phase >= 1.0) {
      phase -= 1.0;
    }

    return value;
  }
};

struct Delay {
  int max_delay_samples{};
  int write_pointer{};
  std::vector<float> delay_buffer{};

  void initialize(int max_delay) {
    max_delay_samples = max_delay;
    write_pointer = 0;
    delay_buffer.resize((size_t)max_delay_samples, 0.0f);
  }

  float my_lerp(float a, float b, float frac) { return a + frac * (b - a); }

  void write(float x) {
    // write value to delay buffer

    delay_buffer.data()[write_pointer] = x;

    // decrement write pointer
    write_pointer += max_delay_samples - 1;
    write_pointer = write_pointer >= max_delay_samples
                        ? write_pointer - max_delay_samples
                        : write_pointer;
  }

  // was int, now float
  float read(float delay_samples) {
    // @WORKSHOP: right now we're reading with no interpolation,
    // but here is where you would apply interpolation...

    // define read pointer relative to write pointer
    auto read_pointer = write_pointer + delay_samples;
    read_pointer = read_pointer >= max_delay_samples
                       ? read_pointer - max_delay_samples
                       : read_pointer;

    // interpolate
    auto rp_a = (int)std::floor(read_pointer);  // i
    auto rp_b = (rp_a + 1) % max_delay_samples;
    auto fraction = read_pointer - std::floor(rp_a);  // f

    auto sample_a = delay_buffer.data()[rp_a];
    auto sample_b = delay_buffer.data()[rp_b];

    // read at read pointer
    // return delay_buffer.data()[read_pointer];
    return my_lerp(sample_a, sample_b, fraction);
  }
};

struct My_Plugin : Plugin {
  float fs{};

  // parameter handles
  float delay_time_ms{100.0f};
  float dry_wet{0.5f};
  float feedback{0.0f};
  float delay_drive_db{0.0f};
  float resonance{1.0};

  // filter freq
  float frequency_01{1.0f};

  // LFO
  float rate{0.0f};
  float depth_time_ms{0.0f};  // Modulation depth

  int mode{};

  int param_count{9};

  struct APFilterState {
    float stage1_ic1eq = 0.0f;
    float stage1_ic2eq = 0.0f;
  };
  APFilterState ap_state[2][NUM_STAGES];  // max 2 channels (stereo)

  // DSP state
  // @WORKSHOP: fill in required processing state
  Delay delay[2]{};

  // LFO State
  LFO lfo[2]{fs, fs};

  inline static const char *features[] = {CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
                                          CLAP_PLUGIN_FEATURE_STEREO, nullptr};
  inline static const clap_plugin_descriptor_t desc = {
      .clap_version = CLAP_VERSION_INIT,
      .id = BUNDLE_ID,
      .name = "Tide Delay",
      .vendor = "CCRMA CLAP WORKSHOP",
      .url = "",
      .manual_url = "",
      .support_url = "",
      .version = "1.0.0",
      .description = "A delay plugin.",
      .features = features,
  };

  explicit My_Plugin(const clap_host_t *host) : Plugin(&desc, host) {}

  ////////////////////////
  // clap_plugin_params //
  ////////////////////////
  bool implementsParams() const noexcept override { return true; }

  uint32_t paramsCount() const noexcept override { return param_count; }

  bool paramsInfo(uint32_t paramIndex,
                  clap_param_info *info) const noexcept override {
    // @WORKSHOP: add parameters here
    if (paramIndex == 0) {
      info->id = 0;
      info->flags = CLAP_PARAM_IS_AUTOMATABLE;
      std::strncpy(info->name, "Delay Time", CLAP_NAME_SIZE - 1);
      info->min_value = 1;
      info->max_value = 1000;
      info->default_value = 100;
    } else if (paramIndex == 1) {
      info->id = 1;
      info->flags = CLAP_PARAM_IS_AUTOMATABLE;
      std::strncpy(info->name, "Dry/Wet", CLAP_NAME_SIZE - 1);
      info->min_value = 0;
      info->max_value = 1;
      info->default_value = 0.5;
    } else if (paramIndex == 2) {
      info->id = 2;
      info->flags = CLAP_PARAM_IS_AUTOMATABLE;
      std::strncpy(info->name, "Feedback", CLAP_NAME_SIZE - 1);
      info->min_value = -0.99f;
      info->max_value = 0.99f;
      info->default_value = 0.0f;
    } else if (paramIndex == 3) {
      info->id = 3;
      info->flags = CLAP_PARAM_IS_AUTOMATABLE;
      std::strncpy(info->name, "Frequency", CLAP_NAME_SIZE - 1);
      info->min_value = 0.0f;
      info->max_value = 1.0f;
      info->default_value = 1.0f;
    } else if (paramIndex == 4) {
      info->id = 4;
      info->flags = CLAP_PARAM_IS_AUTOMATABLE;
      std::strncpy(info->name, "Rate", CLAP_NAME_SIZE - 1);
      info->min_value = RATE_MIN;
      info->max_value = RATE_MAX;
      info->default_value = 0.0f;
    } else if (paramIndex == 5) {
      info->id = 5;
      info->flags = CLAP_PARAM_IS_AUTOMATABLE;
      std::strncpy(info->name, "Depth", CLAP_NAME_SIZE - 1);
      info->min_value = 0.0f;
      info->max_value = 40.0f;
      info->default_value = 0.0f;
    } else if (paramIndex == 6) {
      info->id = 6;
      info->flags = CLAP_PARAM_IS_AUTOMATABLE;
      std::strncpy(info->name, "Drive", CLAP_NAME_SIZE - 1);
      info->min_value = -20.0f;
      info->max_value = 20.0f;
      info->default_value = 0.0f;
    } else if (paramIndex == 7) {
      info->id = 7;
      info->flags = CLAP_PARAM_IS_AUTOMATABLE;
      std::strncpy(info->name, "Resonance", CLAP_NAME_SIZE - 1);
      info->min_value = 0.01f;
      info->max_value = 10.0f;
      info->default_value = 1.0f;
    } else if (paramIndex == 8) {
      info->id = 8;
      info->flags = CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED;
      std::strncpy(info->name, "Mode", CLAP_NAME_SIZE - 1);
      info->min_value = SINE;
      info->max_value = TRIANGLE;
      info->default_value = SINE;
    }

    else {
      return false;
    }
    return true;
  }

  bool paramsValue(clap_id paramId, double *value) noexcept override {
    // @WORKSHOP: return parameter values
    if (paramId == 0)
      *value = (double)delay_time_ms;
    else if (paramId == 1)
      *value = (double)dry_wet;
    else if (paramId == 2)
      *value = (double)feedback;
    else if (paramId == 3)
      *value = (double)frequency_01;
    else if (paramId == 4)
      *value = (double)rate;
    else if (paramId == 5)
      *value = (double)depth_time_ms;
    else if (paramId == 6)
      *value = (double)delay_drive_db;
    else if (paramId == 7)
      *value = (double)resonance;
    else if (paramId == 8)
      *value = (double)mode;
    else
      return false;
    return true;
  }

  bool paramsValueToText(clap_id paramId, double value, char *display,
                         uint32_t size) noexcept override {
    int written;
    if (paramId == 1) {
      written = std::snprintf(display, static_cast<std::size_t>(size), "%.2f%%",
                              value);
    } else if (paramId == 0 || paramId == 5) {
      written = std::snprintf(display, static_cast<std::size_t>(size),
                              "%.2f ms", value);
    } else if (paramId == 6) {
      written = std::snprintf(display, static_cast<std::size_t>(size),
                              "%.2f dB", value);
    }

    else {
      written =
          std::snprintf(display, static_cast<std::size_t>(size), "%.2f", value);
    }

    if (written < 0) return false;
    if (static_cast<uint32_t>(written) >= size) return false;
    return true;
  }

  bool paramsTextToValue(clap_id paramId, const char *display,
                         double *value) noexcept override {
    char *end = nullptr;
    errno = 0;
    double v = std::strtod(display, &end);
    if (end == display) return false;
    if (errno != 0) return false;
    *value = v;
    return true;
  }

  /////////////////////////////
  // clap_plugin_audio_ports //
  /////////////////////////////

  bool implementsAudioPorts() const noexcept override { return true; }

  uint32_t audioPortsCount(bool isInput) const noexcept override { return 1; }

  bool audioPortsInfo(uint32_t index, bool isInput,
                      clap_audio_port_info_t *info) const noexcept override {
    if (index > 0) return false;
    info->id = 0;
    snprintf(info->name, sizeof(info->name), "%s", "My Port Name");
    info->channel_count = 2;
    info->flags = CLAP_AUDIO_PORT_IS_MAIN;
    info->port_type = CLAP_PORT_STEREO;
    info->in_place_pair = CLAP_INVALID_ID;
    return true;
  }

  /////////////////
  // clap_plugin //
  /////////////////

  bool init() noexcept override { return Plugin::init(); }

  bool activate(double sampleRate, uint32_t minFrameCount,
                uint32_t maxFrameCount) noexcept override {
    // @WORKSHOP: fill in activation code
    fs = (float)sampleRate;

    const auto max_delay_samples =
        (int)std::ceil(sampleRate);  // max delay time: 1 second
    for (auto &d : delay) d.initialize(max_delay_samples);

    for (auto &l : lfo) l.setSampleRate(fs);

    return true;
  }

  void handleEvent(const clap_event_header_t *hdr) noexcept {
    if (hdr->space_id == CLAP_CORE_EVENT_SPACE_ID) {
      switch (hdr->type) {
        case CLAP_EVENT_PARAM_VALUE: {
          const auto *ev =
              reinterpret_cast<const clap_event_param_value_t *>(hdr);
          // @WORKSHOP: handle parameter change
          if (ev->param_id == 0)
            delay_time_ms = (float)ev->value;
          else if (ev->param_id == 1)
            dry_wet = (float)ev->value;
          else if (ev->param_id == 2)
            feedback = (float)ev->value;
          else if (ev->param_id == 3)
            frequency_01 = (float)ev->value;
          else if (ev->param_id == 4)
            rate = (float)ev->value;
          else if (ev->param_id == 5)
            depth_time_ms = (float)ev->value;
          else if (ev->param_id == 6)
            delay_drive_db = (float)ev->value;
          else if (ev->param_id == 7)
            resonance = (float)ev->value;
          else if (ev->param_id == 8)
            mode = (int)ev->value;
          break;
        }
        case CLAP_EVENT_TRANSPORT: {
          // TODO: handle transport event
          break;
        }
      }
    }
  }

  clap_process_status process(const clap_process_t *proc) noexcept override {
    // Process incoming events
    const uint32_t nev = proc->in_events->size(proc->in_events);
    for (uint32_t ev_index = 0; ev_index < nev; ++ev_index) {
      const clap_event_header_t *hdr =
          proc->in_events->get(proc->in_events, ev_index);
      handleEvent(hdr);
    }

    // @WORKSHOP: fill in processing code here

    // Filter coefficients
    const float freq_hz =
        map_frequency_param(frequency_01, LP_FREQ_MIN, LP_FREQ_MAX);

    const float w = (float)M_PI * freq_hz / fs;
    const float g = std::tan(w);
    // const float k = std::sqrt(2.0f);
    const float k = 1 / resonance;
    const float gk = g + k;
    const float gt0 = 1.0f / (1.0f + g * gk);
    const float gk0 = gk * gt0;
    const float gt1 = g * gt0;
    const float gk1 = g * gk0;
    const float gt2 = g * gt1;

    // const float rate_hz = map_frequency_param(rate_01, RATE_MIN, RATE_MAX);
    const auto delay_time_samples = delay_time_ms * 0.001f * fs;
    const auto wet_gain = std::sqrt(dry_wet);
    const auto dry_gain = std::sqrt(1.0f - dry_wet);
    const auto delay_drive = db_to_gain(delay_drive_db);

    const uint32_t nchannels = proc->audio_inputs[0].channel_count;
    const uint32_t nframes = proc->frames_count;

    for (uint32_t ch = 0; ch < nchannels; ++ch) {
      auto &state = ap_state[ch];

      auto &l = lfo[ch];
      l.setFrequency(rate);

      for (uint32_t n = 0; n < nframes; ++n) {
        const auto input = proc->audio_inputs[0].data32[ch][n];

        auto md_time_samples =
            delay_time_samples + depth_time_ms * l.getValue(mode);
        md_time_samples = md_time_samples < 0 ? 0 : md_time_samples;

        // read from delay line
        auto delay_out = delay[ch].read(md_time_samples);

        // distort delay output
        auto distort = [](float x) { return x / std::sqrt(1.0f + x * x); };
        delay_out = distort(delay_out * delay_drive);
        delay_out = delay_out > 1.0f ? 1.0f : delay_out;

        // Low-pass Stage
        // low pass the delay output
        // const float t0_1 = delay_out - state[0].stage1_ic2eq;
        // const float v0_1 = gt0 * t0_1 - gk0 * state[0].stage1_ic1eq;
        // const float t1_1 = gt1 * t0_1 - gk1 * state[0].stage1_ic1eq;
        // const float t2_1 = gt2 * t0_1 + gt1 * state[0].stage1_ic1eq;
        // const float v2_1 = t2_1 + state[0].stage1_ic2eq;
        // state[0].stage1_ic1eq += 2.0f * t1_1;
        // state[0].stage1_ic2eq += 2.0f * t2_1;
        // float filtered_sample = v2_1;

        // All-pass Stage
        float filtered_sample = delay_out;
        for (int i = 0; i < NUM_STAGES; i++) {
          // all pass stage
          float t0_1 = filtered_sample - state[i].stage1_ic2eq;
          float v0_1 = gt0 * t0_1 - gk0 * state[i].stage1_ic1eq;
          float t1_1 = gt1 * t0_1 - gk1 * state[i].stage1_ic1eq;
          float t2_1 = gt2 * t0_1 + gt1 * state[i].stage1_ic1eq;
          float v1_1 = t1_1 + state[i].stage1_ic1eq;
          float v2_1 = t2_1 + state[i].stage1_ic2eq;
          state[i].stage1_ic1eq += 2.0f * t1_1;
          state[i].stage1_ic2eq += 2.0f * t2_1;
          filtered_sample = v0_1 + -k * v1_1 + v2_1;
        }

        // write to delay line (mixed with the distorted and LP filtered
        // output)
        const auto delay_in = input + feedback * filtered_sample;
        delay[ch].write(delay_in);

        // dry/wet mix
        float output = wet_gain * filtered_sample + dry_gain * input;

        proc->audio_outputs[0].data32[ch][n] = output;
      }
    }

    return CLAP_PROCESS_CONTINUE;
  }
};

/////////////////////////
// clap_plugin_factory //
/////////////////////////

static uint32_t plugin_factory_get_plugin_count(const clap_plugin_factory *f) {
  return 1;
}

static const clap_plugin_descriptor_t *plugin_factory_get_plugin_descriptor(
    const clap_plugin_factory *f, uint32_t index) {
  return &My_Plugin::desc;
}

static const clap_plugin_t *plugin_factory_create_plugin(
    const clap_plugin_factory *f, const clap_host_t *host,
    const char *plugin_id) {
  if (!clap_version_is_compatible(host->clap_version)) return nullptr;
  if (strcmp(plugin_id, My_Plugin::desc.id) != 0) return nullptr;
  auto p = new My_Plugin{host};
  return p->clapPlugin();
}

static const clap_plugin_factory_t s_plugin_factory = {
    .get_plugin_count = plugin_factory_get_plugin_count,
    .get_plugin_descriptor = plugin_factory_get_plugin_descriptor,
    .create_plugin = plugin_factory_create_plugin,
};

////////////////
// clap_entry //
////////////////

static bool entry_init(const char *plugin_path) { return true; }
static void entry_deinit(void) {}

static const void *entry_get_factory(const char *factory_id) {
  if (!strcmp(factory_id, CLAP_PLUGIN_FACTORY_ID)) return &s_plugin_factory;
  return nullptr;
}

// This symbol will be resolved by the host
CLAP_EXPORT const clap_plugin_entry_t clap_entry = {
    .clap_version = CLAP_VERSION_INIT,
    .init = entry_init,
    .deinit = entry_deinit,
    .get_factory = entry_get_factory,
};
