# R41 stage and doorway correction — 23 November 2026

Joe rejected R40's entrance perspective and waist-up players floating on the stage apron. R41 retains every approved face, original pose and all three banks unchanged. It changes the C display composition only.

The entrance now places a small three-player band on the distant interior stage. Every musician's output is clipped to the doorway opening, below the lintel. The wide shot adds trousers, shoes, stools and steel supports behind the original portraits; all layers scale together, with feet on the stage deck. Dancers remain on the foreground floor. Fractional Q8 scaling uses integer multiplication/shifts, with no allocation or framebuffer.

The main guitar's poses already followed real note attacks. Tiny's mandolin was static in that shot; it now follows the same rhythm-chair attacks. No audio synthesis, sample, call, USB, loader or flash-layout changes. Actual rendered PCM matches R40 bit for bit in15-second Then/Now/Funk replays including a call and Leon request. This is offline evidence; no hardware timing/listening acceptance.

Native tests check entrance pixels cannot escape the doorway, and actual audio renders move both guitar and mandolin poses. The hall sequence now samples real playing rather than only advancing a dancer test clock. R40 remains available unchanged; public R37 is untouched. The source and player are a separate private candidate.

Build: JIELI_TOOLCHAIN=/path/to/pi32v2 python3 tools/build_target.py --base-machine --output-dir build/r41-complete --frozen-cue-sha256 9eb481b61772b5f6e8397af6d8ea58bcf85b9ad36e697bfc0f2da31ff8101f9d. This is the approved R40 Option D header, not the older R37 header.
