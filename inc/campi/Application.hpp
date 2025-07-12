#pragma once
#include <campi/CameraPipeline.hpp>
#include <uvw.hpp>
#include <gst/gst.h>

namespace campi {

class Application {
public:
    Application(int* argc, char** argv[]);
    virtual ~Application();

    // Start the application
    virtual bool start();

    // Stop the application
    virtual bool stop();

    // Run the main loop of the application
    virtual void run();
protected:
    std::shared_ptr<uvw::loop> m_loop;
    CameraPipeline m_cameraPipeline;
    int m_count{ 0 };
};

}