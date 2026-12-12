# SPDX-License-Identifier: GPL-3.0-only
# DSperate's committed PGO profile uses Ubuntu 24.04's GCC 13.3, cross to
# aarch64 on x86-64. Pin the packages as well as the base: the live archive's
# 24.04.2 compiler changes the ELF compiler note and build ID, while the
# core's pinned binary was built with 24.04.1.
FROM ubuntu:24.04@sha256:168a88cc61bdd95c8f871e3903d4e0a525e340c2b28a70dadd6d1503ecc7c391 AS certificates
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends ca-certificates \
    && rm -rf /var/lib/apt/lists/*

FROM ubuntu:24.04@sha256:168a88cc61bdd95c8f871e3903d4e0a525e340c2b28a70dadd6d1503ecc7c391
# Only HTTPS trust enters from the live archive, not its compiler packages.
COPY --from=certificates /etc/ssl/certs/ca-certificates.crt /etc/ssl/certs/ca-certificates.crt

ARG UBUNTU_SNAPSHOT=20261211T000000Z
RUN rm -f /etc/apt/sources.list.d/ubuntu.sources \
    && printf '%s\n' \
        "deb [check-valid-until=no] https://snapshot.ubuntu.com/ubuntu/${UBUNTU_SNAPSHOT}/ noble main universe" \
        "deb [check-valid-until=no] https://snapshot.ubuntu.com/ubuntu/${UBUNTU_SNAPSHOT}/ noble-updates main universe" \
        "deb [check-valid-until=no] https://snapshot.ubuntu.com/ubuntu/${UBUNTU_SNAPSHOT}/ noble-security main universe" \
        > /etc/apt/sources.list

# The indexes remain signature-checked; their historical expiry is ignored.
# Vulkan is headers only, as in DSperate's CI, to keep its PGO objects intact.
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        g++-aarch64-linux-gnu gcc-aarch64-linux-gnu binutils-aarch64-linux-gnu \
        g++-13-aarch64-linux-gnu=13.3.0-6ubuntu2~24.04.1cross1 \
        gcc-13-aarch64-linux-gnu=13.3.0-6ubuntu2~24.04.1cross1 \
        cmake ninja-build git libvulkan-dev ca-certificates \
    && rm -rf /var/lib/apt/lists/*
