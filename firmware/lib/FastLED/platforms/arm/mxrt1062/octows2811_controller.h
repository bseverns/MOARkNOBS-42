#ifndef __INC_OCTOWS2811_CONTROLLER_H
#define __INC_OCTOWS2811_CONTROLLER_H

#ifdef USE_OCTOWS2811

#include "OctoWS2811.h"

FASTLED_NAMESPACE_BEGIN

template<EOrder RGB_ORDER = GRB, uint8_t CHIP = WS2811_800kHz>
class COctoWS2811Controller : public CPixelLEDController<RGB_ORDER, 8, 0xFF> {
  OctoWS2811  *pocto;
  uint8_t *drawbuffer,*framebuffer;

  void _init(int nLeds) {
    if(pocto == NULL) {
      size_t bufferBytes = (size_t)nLeds * 8U * 3U;
      drawbuffer = (uint8_t*)malloc(bufferBytes);
      if(drawbuffer == NULL) {
        framebuffer = NULL;
        return;
      }
      framebuffer = (uint8_t*)malloc(bufferBytes);
      if(framebuffer == NULL) {
        free(drawbuffer);
        drawbuffer = NULL;
        framebuffer = NULL;
        return;
      }

      // byte ordering is handled in show by the pixel controller
      int config = WS2811_RGB;
      config |= CHIP;

#if defined(ARDUINO_TEENSY41) && defined(MN42_SSD1309)
      // MN42v5: only D6 is wired. Black frames on the other pins still drive the mux and ADC inputs.
      static constexpr uint8_t pin[] = {6};
      pocto = new OctoWS2811(nLeds, framebuffer, drawbuffer, config, pin, 1);
#else
      pocto = new OctoWS2811(nLeds, framebuffer, drawbuffer, config);
#endif

      pocto->begin();
    }
  }
public:
  COctoWS2811Controller() { pocto = NULL; drawbuffer = NULL; framebuffer = NULL; }
  virtual int size() { return CLEDController::size() * 8; }

  virtual void init() { /* do nothing yet */ }

  virtual void showPixels(PixelController<RGB_ORDER, 8, 0xFF> &pixels) {
    uint32_t size = pixels.size();
    _init(size);

    if(pocto == NULL) {
      while (pixels.has(1)) {
        pixels.stepDithering();
        pixels.advanceData();
      }
      return;
    }

    uint32_t sizeTimes8 = 8U * size;

    uint32_t index = 0;
    while (pixels.has(1)) {
      for (int lane = 0; lane < 8; lane++) {
        uint8_t r = pixels.loadAndScale0(lane);
        uint8_t g = pixels.loadAndScale1(lane);
        uint8_t b = pixels.loadAndScale2(lane);
#if defined(ARDUINO_TEENSY41) && defined(MN42_SSD1309)
        if (lane == 4) pocto->setPixel(index - 4 * size, r, g, b);
#else
        pocto->setPixel(index, r, g, b);
#endif
        index += size;
      }
      index -= sizeTimes8;
      index++;
      pixels.stepDithering();
      pixels.advanceData();
    }

    pocto->show();
  }

};

FASTLED_NAMESPACE_END

#endif

#endif
