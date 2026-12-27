#ifndef RANSOM_HPP
#define RANSOM_HPP

#include "point-color.hpp"
namespace Ransom {
enum class IntroResult {
    Error = -1,
    NoMoved,
    Moved,
};
/**
 * @brief Draws the initial "stay still" face of Ransom.
 * Creates a window, draws the face, and exits.
 * @param img The path to the drawn image.
 * @returns Returns 0 if the player stayed still, 1 if they did not and -1 if
 * there was an error.
 * @warning SDL video must be initialized.
 */
IntroResult drawIntro(Point2<int> screenDims, const char* img);
} // namespace Ransom

#endif
