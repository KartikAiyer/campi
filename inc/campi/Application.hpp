#pragma once
#include <campi/IPipeline.hpp>
#include <gst/gst.h>
#include <uvw.hpp>

namespace campi {

class Application {
public:
    Application(std::unique_ptr<IPipeline> pipeline, 
        std::shared_ptr<uvw::loop>loop, 
        int* argc, char** argv[]);
    virtual ~Application();

    // Start the application
    virtual bool start();

    // Stop the application
    virtual bool stop();

    // Run the main loop of the application
    virtual void run();
protected:
    std::shared_ptr<uvw::loop> m_loop;
    std::unique_ptr<IPipeline> m_cameraPipeline;
    int m_count{0};
    bool m_playing{false};
};

}