# Party and nearby voice in Original

The source contains an opt-in voice path behind `__VOICE_CONTROL_V1`. The macro
is enabled in paired Original Neuz/World Release source for controlled QA; no
installed game binary has been changed yet. No microphone starts by default. The v5
Voice Chat panel offers On/Off, Party/Nearby, Right Ctrl push to talk, and
mute/unmute for the focused player.

WorldServer derives character, owner, session, party, map and position from
its authenticated CUser. It issues a 30-second one-use bind token. A bounded
worker sends signed state and tokens over a local named pipe; movement updates
are throttled to 500 ms, party changes publish immediately, and logout queues
a signed revoke. Pipe I/O does not occur in the user-manager lock.

The relay uses a CurrentUser DPAPI-protected control key and a new nonce on
each connection. It rejects prior-connection replay, binds a TLS client once,
rechecks party/nearby routing for each Opus frame, and clears state on control
disconnect. Neuz loads VoiceRelay.ini after a World token, then uses a verified
TLS session, Opus capture, bounded send queue, jitter buffer, short packet-loss
concealment, per-speaker mute, and mixed playout. PTT starts released.

## Configuration examples

WorldServer reads VoiceRelay.ini in its working directory:

```ini
[Voice]
ControlPipe=\\.\pipe\FlyffVoiceControl
ProtectedKeyFile=C:\path\outside\source\voice-control.dpapi
```

Neuz reads VoiceRelay.ini next to Neuz.exe:

```ini
[Voice]
Host=127.0.0.1
Port=44999
ServerName=voice.example.test
CaFile=C:\path\outside\source\voice-ca.crt
```

These are examples, not deployed settings. Generate the protected key with
VoiceKeyTool.exe under the same Windows identity as World and relay. Keep real
relay TLS keys and QA certificates outside the game distribution.

## Verification and remaining gates

`build-route-test.cmd` checks routing, binding, replay, codec, audio lifecycle,
TLS, jitter, and protected key behavior. `build-world-worker-test.cmd` checks
fail-closed startup. `build-connected.cmd` and `test-connected.ps1` run a local
two-client fixture that has passed protected World control, two one-use binds,
verified TLS, and relayed Opus decode through the bounded World worker.

Guarded normal Neuz and World builds passed. Relay deployment with the
file-only local QA configuration and actual two-client in-game QA remain
required before treating voice as accepted. In-game QA must cover audio, party/nearby transitions,
movement, logout/rejoin, device failure, latency, CPU/bandwidth, and gameplay
responsiveness. If in-game QA fails, restore the paired prior installed binaries and disable
the macro in both Release profiles together.
