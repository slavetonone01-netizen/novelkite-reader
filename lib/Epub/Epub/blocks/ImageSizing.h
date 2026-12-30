#pragma once

#include <cstdint>

// Display size of an EPUB image. Pure math so host tests can cover it.
namespace imageSizing {

// Image and CSS pixels assume a 96 dpi screen. The panels are about 220 dpi,
// so pixel-for-pixel images look half their intended size.
constexpr int CSS_PX_SCALE = 2;

// Images this many em tall or less are glyph-like (icons, inline symbols).
constexpr int GLYPH_MAX_EMS = 2;

struct Size {
  int width;
  int height;
};

struct Input {
  int srcWidth;
  int srcHeight;
  int containerWidth;  // text width the image may fill
  int pageHeight;
  int emPx;
  // Resolved CSS width/height in device pixels; 0 when not set.
  int cssWidth = 0;
  int cssHeight = 0;
  // The CSS length is absolute (px/pt), so it follows the CSS pixel scale.
  bool cssWidthAbsolute = false;
  bool cssHeightAbsolute = false;
  bool inlineWithText = false;  // text precedes the image in its paragraph
};

inline int scaleDiv(int value, int mul, int div) {
  return div > 0 ? static_cast<int>((static_cast<int64_t>(value) * mul + div / 2) / div) : value;
}

inline Size displaySize(const Input& in) {
  const bool hasW = in.cssWidth > 0;
  const bool hasH = in.cssHeight > 0;
  // Size the author asked for, before the CSS pixel scale.
  Size size{in.srcWidth, in.srcHeight};
  bool absW = true;
  bool absH = true;
  if (hasW && hasH) {
    size = {in.cssWidth, in.cssHeight};
    // Scale both axes or neither, so mixed units keep the requested shape.
    absW = absH = in.cssWidthAbsolute && in.cssHeightAbsolute;
  } else if (hasW) {
    size = {in.cssWidth, scaleDiv(in.cssWidth, in.srcHeight, in.srcWidth)};
    absW = absH = in.cssWidthAbsolute;
  } else if (hasH) {
    size = {scaleDiv(in.cssHeight, in.srcWidth, in.srcHeight), in.cssHeight};
    absW = absH = in.cssHeightAbsolute;
  }

  // Icons and images inside a line of text keep their pixel size.
  const bool glyphLike = in.inlineWithText || size.height <= GLYPH_MAX_EMS * in.emPx;
  if (!glyphLike) {
    if (absW) size.width *= CSS_PX_SCALE;
    if (absH) size.height *= CSS_PX_SCALE;
  }

  // Fit the text width and the page, keeping the aspect ratio.
  if (size.width > in.containerWidth && in.containerWidth > 0) {
    size.height = scaleDiv(size.height, in.containerWidth, size.width);
    size.width = in.containerWidth;
  }
  if (size.height > in.pageHeight && in.pageHeight > 0) {
    size.width = scaleDiv(size.width, in.pageHeight, size.height);
    size.height = in.pageHeight;
  }
  if (size.width < 1) size.width = 1;
  if (size.height < 1) size.height = 1;
  return size;
}

}  // namespace imageSizing
