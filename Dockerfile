FROM nixpkgs/nix:nixos-23.11

ARG ZMK_REF=v26.09

ENV PATH=/root/.nix-profile/bin:/usr/bin:/bin

RUN <<EOF
    set -euo pipefail
    nix-env -iA cachix -f https://cachix.org/api/v1/install
    cachix use moergo-glove80-zmk-dev
    git clone --depth 1 --branch "${ZMK_REF}" https://github.com/moergo-sc/zmk /src
    cd /src
    nix-shell --run true -A zmk ./default.nix
EOF

COPY --chmod=755 <<EOF /bin/entrypoint.sh
#!/usr/bin/env bash
set -euo pipefail
echo "Building Glove80 firmware with moergo-sc/zmk ${ZMK_REF}" >&2
nix-build /config/config --arg firmware 'import /src/default.nix {}' -j2 -o /tmp/combined --show-trace
install -o "\$UID" -g "\$GID" /tmp/combined/glove80.uf2 /out/glove80.uf2
EOF

ENTRYPOINT ["/bin/entrypoint.sh"]
