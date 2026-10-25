module;

export module renderer;

import :pipeline;
import core;

namespace vk {
class Renderer {
    Renderer(vk::CoreContext coreCtx) {
        PipelineBuilder pipelineBuilder(coreCtx.getDevice());
    }
};
}  // namespace vk
