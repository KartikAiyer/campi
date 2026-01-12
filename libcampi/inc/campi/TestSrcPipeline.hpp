#pragma once

#include <campi/MediaPipelineBase.hpp>

namespace campi {
class TestSrcPipeline : public MediaPipelineBase {
public:
    TestSrcPipeline(std::shared_ptr<uvw::loop> loop = uvw::loop::get_default())
        : MediaPipelineBase(loop) {}
    ~TestSrcPipeline() override = default;

protected:
    GstElement* create_pipeline() override;
    bool start_pipeline() override;
    void install_format_location_callback();
};
} // namespace campi