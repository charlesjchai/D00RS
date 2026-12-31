#ifndef RANSOM_HPP
#define RANSOM_HPP

#include "shared.hpp"
#include <string>

namespace Ransom {
enum class IntroResult {
    Error = -1,
    NoMoved,
    Moved,
};
/**
 * @brief Draws the initial "stay still" face of Ransom.
 * Creates a window, draws the face, and exits.
 * @param screenDims The dimensions of the screen.
 * @param soundPath The path to the audio played during the function.
 * @param faceImg The path to the face image.
 * @param signImg The path to the stop sign image.
 * @returns Returns an IntroResult depending on if there was an error or not.
 * @warning SDL audio and video must be initialized.
 */
IntroResult drawIntro(Point2<int> screenDims, const std::string& soundPath,
                      const std::string& faceImg, const std::string& signImg);
} // namespace Ransom
/**
 * @brief Draws the first jumpscare of Ransom, triggered by movement.
 * @param screenDims The dimensions of the screen.
 * @param faceImg The path to the jumpscare image.
 * @returns Returns an IntroResult depending on if there was an error or not.
 * @warning SDL audio, video and TTF must be initialized.
 */
bool drawJumpscare(Point2<int> screenDims, const std::string& fontPath, const std::string& jumpscareImg);
#endif
