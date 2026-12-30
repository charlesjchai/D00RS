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
 * @param img The path to the drawn image.
 * @returns Returns an IntroResult depending on if there was an error or not.
 * @warning SDL video must be initialized.
 */
IntroResult drawIntro(Point2<int> screenDims, const std::string& soundPath,
                      const std::string& faceImg, const std::string& signImg,
                      const std::string& staticImgPrefix,
                      const std::string& staticImgSuffix);
} // namespace Ransom

bool drawJumpscare(Point2<int> screenDims, const std::string& soundPath,
                   const std::string& jumpscareImg);
#endif
