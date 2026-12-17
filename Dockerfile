FROM nixpkgs/nix:nixos-23.11

# The ZMK source to build against: MoErgo's fork, or a fork carrying a
# community build (see ZMK_REPO and ZMK_REF in Taskfile.yml).
ARG ZMK_REPO=https://github.com/moergo-sc/zmk
ARG ZMK_REF=v26.09

ENV PATH=/root/.nix-profile/bin:/usr/bin:/bin

RUN <<EOF
    set -euo pipefail
    nix-env -iA cachix -f https://cachix.org/api/v1/install
    cachix use moergo-glove80-zmk-dev
    git init -q /src
    cd /src
    git fetch -q --depth 1 "${ZMK_REPO}" "${ZMK_REF}"
    git checkout -q FETCH_HEAD
    nix-shell --run true -A zmk ./default.nix
EOF

COPY --chmod=755 <<EOF /bin/entrypoint.sh
#!/usr/bin/env bash
set -euo pipefail
echo "Building Glove80 firmware with ${ZMK_REPO} ${ZMK_REF}" >&2
shopt -s nullglob
for patch in /config/patches/*.patch; do
  echo "Applying \$(basename "\$patch")" >&2
  git -C /src apply "\$patch"
done
# One half at a time, one compiler at a time: the keymap is large enough that
# two parallel builds run out of memory in a 2 GB Docker VM.
nix-build /config/config --arg firmware 'import /src/default.nix {}' -j1 --cores 1 -o /tmp/combined --show-trace
install -o "\$UID" -g "\$GID" /tmp/combined/glove80.uf2 /out/glove80.uf2
EOF

ENTRYPOINT ["/bin/entrypoint.sh"]
