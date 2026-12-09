#pragma once

#include <stdint.h>

// 完整 AB 相状态机。update() 只在累计到一个机械格时返回 -1/+1。
class EncoderDecoder {
public:
  explicit EncoderDecoder(int16_t stepsPerDetent = 4, bool reverse = false)
      : stepsPerDetent_(stepsPerDetent > 0 ? stepsPerDetent : 4), reverse_(reverse) {}

  void begin(uint8_t state) {
    state_ = state & 0x03;
    accumulator_ = 0;
  }

  int8_t update(uint8_t nextState) {
    const uint8_t next = nextState & 0x03;
    const uint8_t transition = static_cast<uint8_t>((state_ << 2) | next);
    const int8_t delta = TRANSITIONS[transition];
    state_ = next;
    if (delta == 0) return 0;

    accumulator_ = static_cast<int16_t>(accumulator_ + delta);
    if (accumulator_ >= stepsPerDetent_) {
      accumulator_ = static_cast<int16_t>(accumulator_ - stepsPerDetent_);
      return reverse_ ? -1 : 1;
    }
    if (accumulator_ <= -stepsPerDetent_) {
      accumulator_ = static_cast<int16_t>(accumulator_ + stepsPerDetent_);
      return reverse_ ? 1 : -1;
    }
    return 0;
  }

private:
  static constexpr int8_t TRANSITIONS[16] = {
      0, 1, -1, 0,
      -1, 0, 0, 1,
      1, 0, 0, -1,
      0, -1, 1, 0,
  };

  uint8_t state_ = 0;
  int16_t accumulator_ = 0;
  int16_t stepsPerDetent_;
  bool reverse_;
};

constexpr int8_t EncoderDecoder::TRANSITIONS[16];
