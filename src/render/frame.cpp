#include "domkrat3d/render/frame.hpp"

namespace dk {

void Frame::clear() {
    scene.clear();
    ui.clear();
    stats = {};
}

}  // namespace dk
