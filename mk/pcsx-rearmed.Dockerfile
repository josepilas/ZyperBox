# The image mk/build-pcsx-rearmed.sh builds the PlayStation core in: the
# compiler libretro's buildbot built it with, so the core ZyperOS builds
# differs from the buildbot core it shipped up to 1.0.5 by its patches and
# nothing else. That core says which compiler: its .comment is "GCC: (Ubuntu
# 12.3.0-1ubuntu1~22.04.3) 12.3.0", Ubuntu 22.04's gcc-12, run as a
# linux/arm64 container (natively on an Apple Silicon Mac).
#
#   docker build --platform linux/arm64 -f mk/pcsx-rearmed.Dockerfile -t zyperos-pcsx-rearmed mk
# Bootstrap HTTPS trust from Ubuntu's signed live archive in a separate
# stage. Only its certificate bundle enters the compiler image: its package
# versions cannot change the toolchain or the core.
FROM ubuntu:22.04@sha256:9abcaffc92a5279fff3a6a41635c0800ea33e528425fb389658806476e7defde AS certificates
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends ca-certificates \
    && rm -rf /var/lib/apt/lists/*

FROM ubuntu:22.04@sha256:9abcaffc92a5279fff3a6a41635c0800ea33e528425fb389658806476e7defde
COPY --from=certificates /etc/ssl/certs/ca-certificates.crt /etc/ssl/certs/ca-certificates.crt

# A pinned compiler also needs the repository state that supplied its
# dependencies. Jammy's live security archive now selects gcc-12-base .4,
# which cannot satisfy this compiler's exact .3 dependency. This snapshot
# predates that update and reproduces the successful 2026-12-11 build.
# The snapshot serves arm64 under /ubuntu too. Its signed indexes are
# deliberately historical, so their expiry is ignored, not their signatures.
ARG UBUNTU_SNAPSHOT=20261211T000000Z
RUN printf '%s\n' \
        "deb [check-valid-until=no] https://snapshot.ubuntu.com/ubuntu/${UBUNTU_SNAPSHOT}/ jammy main universe" \
        "deb [check-valid-until=no] https://snapshot.ubuntu.com/ubuntu/${UBUNTU_SNAPSHOT}/ jammy-updates main universe" \
        "deb [check-valid-until=no] https://snapshot.ubuntu.com/ubuntu/${UBUNTU_SNAPSHOT}/ jammy-security main universe" \
        > /etc/apt/sources.list

RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        gcc-12=12.3.0-1ubuntu1~22.04.3 \
        libc6-dev \
        make \
        binutils \
    && rm -rf /var/lib/apt/lists/*

# Where libretro's CI builds it (its Makefile.libretro knows the path)
WORKDIR /builds/libretro/pcsx_rearmed
