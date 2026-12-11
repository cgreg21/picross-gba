# Build environment for the GBA ROM (devkitARM + Butano), matching CI.
# Usage: docker build -t picross-gba-build . && docker run --rm -v "${PWD}:/src" picross-gba-build
FROM devkitpro/devkitarm:latest

RUN apt-get update \
    && apt-get install -y --no-install-recommends git python3 python3-pil ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
CMD ["bash", "-lc", "python3 tools/setup_butano.py && python3 tools/build_dist.py"]
