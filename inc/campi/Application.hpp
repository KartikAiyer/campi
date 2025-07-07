#pragma once
#include <campi/CameraPipeline.hpp>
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
    CameraPipeline m_cameraPipeline;
    GMainLoop* m_mainLoop{ nullptr };
    int m_count{ 0 };
};

}