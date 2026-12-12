# Build windimp from the checked-out source tree (no network access to
# private repositories and no credentials are needed).
FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential \
        automake \
        autoconf \
        pkg-config \
        libglib2.0-dev \
        libgsl-dev \
        libfftw3-dev \
        python3 \
    && rm -rf /var/lib/apt/lists/*

COPY . /opt/windimp

# build, run the regression tests, install to /usr/local/bin
RUN cd /opt/windimp/src \
    && aclocal && autoheader && automake --add-missing && autoconf \
    && ./configure \
    && make \
    && make check \
    && make install

WORKDIR /root
CMD ["bash"]
