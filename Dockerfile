ARG NCS_VERSION=v3.4.3
FROM ghcr.io/nrfconnect/sdk-nrf-toolchain:${NCS_VERSION}

# apparently ARGs spent needs to be redeclared for another use
ARG NCS_VERSION=v3.4.3
WORKDIR /workdir/ncs
RUN west init -m https://github.com/nrfconnect/sdk-nrf --mr ${NCS_VERSION} \
 && west update --narrow -o=--depth=1 \
 && west zephyr-export

 # stops git for complaining about folder owned by another user
 RUN git config --global --add safe.directory '*'
 RUN touch /jlink/license_processed