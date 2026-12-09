#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <vector>

#include "EncoderDecoder.h"

static std::vector<int> run(EncoderDecoder &decoder, std::initializer_list<uint8_t> states) {
  std::vector<int> events;
  for (uint8_t state : states) {
    const int8_t event = decoder.update(state);
    if (event != 0) events.push_back(event);
  }
  return events;
}

static void testForwardAndBackward() {
  EncoderDecoder decoder;
  decoder.begin(0);
  assert((run(decoder, {1, 3, 2, 0}) == std::vector<int>{1}));
  assert((run(decoder, {2, 3, 1, 0}) == std::vector<int>{-1}));
}

static void testBounceDoesNotReverseOrDuplicate() {
  EncoderDecoder decoder;
  decoder.begin(0);
  assert((run(decoder, {1, 3, 2, 3, 2, 0}) == std::vector<int>{1}));
  assert((run(decoder, {2, 3, 1, 3, 1, 0}) == std::vector<int>{-1}));
  assert(run(decoder, {0, 0, 0}).empty());
}

static void testIllegalJumpsDoNotInventSteps() {
  EncoderDecoder decoder;
  decoder.begin(0);
  assert(run(decoder, {3, 0, 3, 0}).empty());
}

static void testFastRotationAndReverseOption() {
  EncoderDecoder decoder(4, false);
  decoder.begin(0);
  int count = 0;
  for (int i = 0; i < 50; ++i) count += run(decoder, {1, 3, 2, 0}).size();
  assert(count == 50);

  EncoderDecoder reversed(4, true);
  reversed.begin(0);
  assert((run(reversed, {1, 3, 2, 0}) == std::vector<int>{-1}));
}

static void testAlternateDetentResolution() {
  EncoderDecoder decoder(2, false);
  decoder.begin(0);
  assert((run(decoder, {1, 3}) == std::vector<int>{1}));
  assert((run(decoder, {2, 0}) == std::vector<int>{1}));
}

int main() {
  testForwardAndBackward();
  testBounceDoesNotReverseOrDuplicate();
  testIllegalJumpsDoNotInventSteps();
  testFastRotationAndReverseOption();
  testAlternateDetentResolution();
  std::cout << "EncoderDecoder: all tests passed\n";
  return 0;
}
