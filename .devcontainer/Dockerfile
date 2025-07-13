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
  software-properties-common \
  curl \
  wget \
  pkg-config \
  gettext \
  gnupg \
  libssl-dev \
  tree \
  bat \
  cppcheck \
  time \
  sudo \
  libevent-dev \
  clangd \
  ncurses-dev \
  bison \
  pkg-config \
  fd-find \
  automake \
  libncurses5-dev \
  unzip \
  && rm -rf /var/lib/apt/lists/*


RUN wget https://github.com/Kitware/CMake/releases/download/v4.0.2/cmake-4.0.2-linux-aarch64.sh -q -O /tmp/cmake-install.sh \
  && chmod u+x /tmp/cmake-install.sh \
  && mkdir -p /opt/cmake \
  && /tmp/cmake-install.sh --skip-license --prefix=/opt/cmake \
  && ln -s /opt/cmake/bin/* /usr/local/bin/ \
  && rm /tmp/cmake-install.sh

RUN curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.3/install.sh | bash \
  && . ~/.nvm/nvm.sh \
  && nvm install 22 

RUN add-apt-repository ppa:longsleep/golang-backports && apt-get update && apt-get install -y golang-go && rm -rf /var/lib/apt/lists/* 

# Install Conan
RUN pip install conan

# Install Node and npm for nvim plugins that need it.
RUN curl -fsSL https://deb.nodesource.com/setup_20.x | bash - && \
  apt-get install -y nodejs && \
        npm install -g npm@8.19.4

# Create user
ARG UNAME
ARG UID=1000 # This will be remapped to the host user UID by the container orchestrator
ARG GID=1000 # This will be remapped to the host user GID by the container orchestrator
RUN groupadd --gid $GID $UNAME || true
RUN useradd -m -u $UID -g $GID -s /bin/bash $UNAME && \
  usermod -aG sudo $UNAME && \
  echo "$UNAME ALL=(ALL) NOPASSWD: ALL" >> /etc/sudoers

USER ${UNAME}

WORKDIR /home/$UNAME

RUN mkdir -p /home/$UNAME/.config && mkdir -p /home/$UNAME/.local
ENV PATH=/home/$UNAME/.local/bin:${PATH}

RUN curl https://pyenv.run | bash

ENV PYENV_ROOT /home/$UNAME/.pyenv
ENV PATH=${PYENV_ROOT}/bin:$PATH

RUN /bin/bash -c 'eval "$(pyenv init -)" && pyenv install 3.12 && pyenv global 3.12'
RUN /bin/bash -c 'echo "$(pyenv init - bash)" >> ~/.bashrc'

# Install Rust using rustup for the developer user
RUN curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
ENV PATH="/home/${UNAME}/go/bin:/home/${UNAME}/.cargo/bin:${PATH}"
ENV CARGO_HOME="/home/${UNAME}/.cargo"
ENV RUSTUP_HOME="/home/${UNAME}/.rustup"
ENV GOPATH="/home/${UNAME}/go"

# Configure Rust and install ripgrep
RUN /bin/bash -c '. "$HOME/.cargo/env" && \
  rustup default stable && \
  rustup update && \
  cargo install ripgrep && \
  chmod +x $HOME/.cargo/bin/rg'

RUN go install github.com/fcying/compiledb-go/cmd/compiledb@latest
ENV TERM=xterm-256color

RUN git clone --depth 1 https://github.com/junegunn/fzf.git /home/${UNAME}/.fzf && /home/${UNAME}/.fzf/install
RUN echo "set -o vi" >> $HOME/.bashrc

# Install zoxide
RUN curl -sSfL https://raw.githubusercontent.com/ajeetdsouza/zoxide/main/install.sh | sh
# Install fzf and its dependencies
RUN git clone https://github.com/tmux/tmux.git && cd tmux && sh autogen.sh && ./configure && make && sudo make install && cd - && rm -rf tmux
RUN cargo install --locked bat

# Clone neovim repository
RUN git clone https://github.com/neovim/neovim.git

# Create build directory and build neovim
RUN /bin/bash -c 'cd neovim && \
  make CMAKE_BUILD_TYPE=Release CMAKE_INSTALL_PREFIX=/home/${UNAME}/.local && \
  make CMAKE_INSTALL_PREFIX=/home/${UNAME}/.local install'

RUN git clone https://github.com/KartikAiyer/nvim.git /home/${UNAME}/.config/nvim
RUN chown -R ${UNAME}:${UNAME} /home/${UNAME}/.config/nvim

