# Use Ubuntu 22.04 as base image
FROM ubuntu:jammy

# Install core dependencies
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y \
    build-essential \
    git \
    ninja-build \
    python3-pip \
    python3-jinja2 \
    python3-yaml \
    libboost-dev \
    libgnutls28-dev \
    libtiff-dev \
    libdrm-dev \
    libjpeg-dev \
    libsdl2-dev \
    libyaml-dev \
    curl \
    wget

RUN wget https://github.com/Kitware/CMake/releases/download/v4.0.2/cmake-4.0.2-linux-aarch64.sh -q -O /tmp/cmake-install.sh \
      && chmod u+x /tmp/cmake-install.sh \
    && mkdir -p /opt/cmake \
    && /tmp/cmake-install.sh --skip-license --prefix=/opt/cmake \
    && ln -s /opt/cmake/bin/* /usr/local/bin/ \
    && rm /tmp/cmake-install.sh

# Install Conan
RUN pip install conan

# Create user
ARG UNAME
ARG UID=1000
ARG GID=1000
RUN groupadd --gid ${GID} $UNAME || true
RUN useradd -m -u ${UID} -g ${GID} -s /bin/bash $UNAME
USER ${UNAME}
