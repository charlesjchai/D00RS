#ifndef A90_H
#define A90_H

namespace A90 {
/**
 * @brief Draws the initial "stay still" face of A-90.
 * Creates a window, draws the face, and exits.
 * @param img The path to the drawn image.
 * @returns Returns -1 on error.
 * @warning SDL video must be initialized.
 */
int drawStillFace(const char* img);
} // namespace A90

#endif
