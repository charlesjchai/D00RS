#ifndef RANSOM_HPP
#define RANSOM_HPP

#include "shared.hpp"
#include <span>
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
 * @returns Returns an IntroResult depending the outcome.
 * @warning SDL video and audio must be initialized.
 */
IntroResult drawIntro(Point2<int> screenDims, const std::string& soundPath,
                      const std::string& faceImg, const std::string& signImg);
/**
 * @brief Draws the first jumpscare of Ransom, triggered by movement.
 * @param screenDims The dimensions of the screen.
 * @param faceImg The path to the jumpscare image.
 * @returns Returns true if success, false if failure.
 * @warning SDL video, audio and TTF must be initialized.
 */
bool drawJumpscare(Point2<int> screenDims, const std::string& fontPath,
                   const std::string& jumpscareImg);
enum class WindowsResult {
    Error = -1,
    Won,
    Lost,
};
/**
 * @brief Draws the part of ransom where windows bounce around the screen.
 * @param screenDims The dimensions of the screen.
 * @param musicPath The path to the music to be played.
 * @param fontPath The path to the font used.
 * @param smallFaceImg The path to the small face displayed on the main window.
 * @param windowFaceImg The path to the faces displayed randomly on the screen.
 * @param coinImg The path to the coin image to be used.
 * @param windowImgs The paths to the images displayed on the windows.
 * @param windowNames The names of the windows.
 * @returns Returns a WindowsResult depending on the outcome.
 * @warning SDL video, audio and TTF must be initialized.
 */
WindowsResult drawWindows(Point2<int> screenDims, const std::string& musicPath,
                          const std::string& fontPath,
                          const std::string& smallFaceImg,
                          const std::string& windowFaceImg,
                          const std::string& coinImg,
                          std::span<const std::string> windowImgs,
                          std::span<const std::string> windowNames);
} // namespace Ransom
#endif
