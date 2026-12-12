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
        unzip \
    && rm -rf /var/lib/apt/lists/*

# The source tree, including the bundled cephes-lib.zip
COPY . /opt/windimp

# cephes math library (bundled as cephes-lib.zip)
RUN cd /opt \
    && unzip -q /opt/windimp/cephes-lib.zip \
    && cd cephes-lib \
    && aclocal && automake --add-missing && autoconf \
    && ./configure && make

# windimp: build, run the regression tests, install to /usr/local/bin
RUN cd /opt/windimp/src \
    && aclocal && autoheader && automake --add-missing && autoconf \
    && CEPHES_PATH=/opt/cephes-lib ./configure \
    && make \
    && make check \
    && make install

WORKDIR /root
CMD ["bash"]
