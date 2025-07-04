# Dev Container Setup

The cross-platform build is meant to run within a linux based continer. I 
couldn't get it to build on the Mac for the gcc version that bookwork 
libraries were built with. (I didn't manage to build the gcc version on my MAC).
Instead I cretaed a separate devconainer based project and 
built the toolchain targeting linux and put its intsallation folder in this project.

I could just use the devcontainer in VSCode, but I want to run nvim inside the
devcontainer and use that. So my dockerfile is a lot larger in order to run 
nvim with my specific nvim configuration.

